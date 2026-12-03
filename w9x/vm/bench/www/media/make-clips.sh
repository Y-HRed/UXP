#!/bin/sh
# Test clips for media.sh (needs ffmpeg with libx264, libvpx, libopus, libmp3lame).
# h264.mp4 matches Invidious/YouTube itag 18: 640x360 H.264 Main + AAC-LC.
cd "$(dirname "$0")"
S="-f lavfi -i testsrc2=size=640x360:rate=30 -f lavfi -i sine=frequency=440:sample_rate=44100 -t 20"
ffmpeg -y $S -c:v libx264 -profile:v main -level 3.0 -pix_fmt yuv420p -b:v 500k -g 60 -c:a aac -b:a 96k -ac 2 -movflags +faststart h264.mp4
ffmpeg -y $S -c:v libvpx -b:v 500k -c:a libvorbis -b:a 96k -ac 2 vp8.webm
ffmpeg -y $S -c:v libvpx-vp9 -b:v 400k -deadline realtime -cpu-used 8 -c:a libopus -b:a 96k -ac 2 vp9.webm
ffmpeg -y -f lavfi -i sine=frequency=440:sample_rate=44100 -t 10 -c:a libmp3lame -b:a 128k tone.mp3
