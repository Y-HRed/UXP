/* World transforms for Windows 9x GDI, which has no GM_ADVANCED mode.
   Like KernelEx: pretend SetGraphicsMode(GM_ADVANCED) works, and emulate
   scale + translate transforms with the MM_ANISOTROPIC mapping mode.
   Rotation and shear can't be expressed that way and fail. */
#include "w9xutil.h"
#include <math.h>

#define REALGDI(name) \
    static __typeof__(&name) real_##name; \
    if (!real_##name) real_##name = (__typeof__(&name))w9xu_real("gdi32.dll", #name)

int WINAPI w9x_SetGraphicsMode(HDC hdc, int mode)
{
    int r;
    REALGDI(SetGraphicsMode);
    r = real_SetGraphicsMode(hdc, mode);
    if (!r && mode == GM_ADVANCED)
        return GM_COMPATIBLE;   /* "previous mode" -> success */
    return r;
}

/* 9x GDI coordinates are 16-bit: keep extents well inside that. */
#define EXT_DEN 1024

static int to_ext(double f, int *num, int *den)
{
    double v = f * EXT_DEN;
    int d = EXT_DEN;
    while (fabs(v) > 16000 && d > 1) { v /= 2; d /= 2; }
    if (fabs(v) > 16000)
        return 0;
    *num = (int)floor(v + 0.5);
    if (*num == 0)
        *num = v < 0 ? -1 : 1;
    *den = d;
    return 1;
}

static int is0(double x) { return x > -1e-6 && x < 1e-6; }

BOOL WINAPI w9x_SetWorldTransform(HDC hdc, const XFORM *xf)
{
    int vx, wx, vy, wy;
    if (!xf || !is0(xf->eM12) || !is0(xf->eM21) || is0(xf->eM11) || is0(xf->eM22)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    if (fabs(xf->eM11 - 1.0) < 1e-6 && fabs(xf->eM22 - 1.0) < 1e-6) {
        SetMapMode(hdc, MM_TEXT);
    } else {
        if (!to_ext(xf->eM11, &vx, &wx) || !to_ext(xf->eM22, &vy, &wy)) {
            SetLastError(ERROR_INVALID_PARAMETER);
            return FALSE;
        }
        SetMapMode(hdc, MM_ANISOTROPIC);
        SetWindowExtEx(hdc, wx, wy, 0);
        SetViewportExtEx(hdc, vx, vy, 0);
    }
    SetWindowOrgEx(hdc, 0, 0, 0);
    SetViewportOrgEx(hdc, (int)floor(xf->eDx + 0.5), (int)floor(xf->eDy + 0.5), 0);
    return TRUE;
}

BOOL WINAPI w9x_GetWorldTransform(HDC hdc, LPXFORM xf)
{
    POINT org;
    SIZE we, ve;
    if (!xf) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    xf->eM12 = xf->eM21 = 0;
    xf->eM11 = xf->eM22 = 1;
    if (GetMapMode(hdc) == MM_ANISOTROPIC && GetWindowExtEx(hdc, &we) && GetViewportExtEx(hdc, &ve) &&
        we.cx && we.cy) {
        xf->eM11 = (FLOAT)ve.cx / we.cx;
        xf->eM22 = (FLOAT)ve.cy / we.cy;
    }
    GetViewportOrgEx(hdc, &org);
    xf->eDx = (FLOAT)org.x;
    xf->eDy = (FLOAT)org.y;
    return TRUE;
}

BOOL WINAPI w9x_ModifyWorldTransform(HDC hdc, const XFORM *xf, DWORD mode)
{
    XFORM cur, r;
    if (mode == MWT_IDENTITY) {
        SetMapMode(hdc, MM_TEXT);
        SetWindowOrgEx(hdc, 0, 0, 0);
        SetViewportOrgEx(hdc, 0, 0, 0);
        return TRUE;
    }
    if (!xf || !w9x_GetWorldTransform(hdc, &cur))
        return FALSE;
    /* scale/translate only: [a 0;0 d; e f] */
    if (mode == MWT_LEFTMULTIPLY) {          /* xf * cur */
        r.eM11 = xf->eM11 * cur.eM11;
        r.eM22 = xf->eM22 * cur.eM22;
        r.eDx = xf->eDx * cur.eM11 + cur.eDx;
        r.eDy = xf->eDy * cur.eM22 + cur.eDy;
    } else if (mode == MWT_RIGHTMULTIPLY) {  /* cur * xf */
        r.eM11 = cur.eM11 * xf->eM11;
        r.eM22 = cur.eM22 * xf->eM22;
        r.eDx = cur.eDx * xf->eM11 + xf->eDx;
        r.eDy = cur.eDy * xf->eM22 + xf->eDy;
    } else {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    if (!is0(xf->eM12) || !is0(xf->eM21)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    r.eM12 = r.eM21 = 0;
    return w9x_SetWorldTransform(hdc, &r);
}
