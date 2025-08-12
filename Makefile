CXXFLAGS=\
	-std=c++20\

.PHONY: lum.mp4

build/lum.exe: lum.cpp
	g++ $(CXXFLAGS) lum.cpp -o build/lum.exe

lum.mp4:
	ffmpeg -y\
		-i lumseq/%d.png\
		lum.mp4\

