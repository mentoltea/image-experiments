#define STB_IMAGE_WRAPPER_IMPLEMENTATION
#include "stbimg/image.hpp"

#include <iostream>
#include <format>
#include <thread>
#include <vector>
#include <time.h>
#include <chrono>
#include <atomic>

Image alg(const Image& original, double k) {
    Image copy = original;
    for (int x=0; x<copy.width; x++) {
        for (int y=0; y<copy.height; y++) {
            ColorRGBA rgba = copy.get_color(x, y);
            ColorYCbCrA ybra = rgba; // [-0.5, 0.5]

            ybra.y += 0.5; ybra.cb += 0.5; ybra.cr += 0.5;

            double gray = (rgba.r + rgba.g + rgba.b)/3;
            double diff = ybra.y - gray;

            double shifted = diff;

            ColorRGBA fnl = k*ColorRGBA(shifted, shifted, shifted);

            copy.set_color(x, y, copy.get_color(x,y) - fnl);
        }
    }   
    return copy;
}

void update_thread_statistics(int thread_id_max, int thread_id, int done, int of);

void generate_images(int thread_id_max, int thread_id, const Image& image, int from, int to, double step) {
    for (int i=from; i<to; i++) {
        if ((i-from)%10 == 0) {
            update_thread_statistics(thread_id_max, thread_id, (i-from), (to-from));
        }
        double k = i*step;
        Image modified = alg(image, k);
        modified.save_png( std::format("lumseq/{0}.png", i) );
    }
    update_thread_statistics(thread_id_max, thread_id, (to-from), (to-from));
}

void start_thread_statistics(int thread_id, int done, int of) {
    std::cout 
    << std::format( "THREAD [{0}] : {1}/{2}", thread_id, done, of )
    << std::endl;
}

void update_thread_statistics(int thread_id_max, int thread_id, int done, int of) {
    static std::atomic_flag is_updating = ATOMIC_FLAG_INIT;

    while (is_updating.test_and_set(std::memory_order_acquire)) {
    }
    int lines_up = thread_id_max - thread_id + 1;
    std::cout << "\x1b[" << lines_up << "F" << std::flush;
    start_thread_statistics(thread_id, done, of);
    std::cout << "\x1b[" << lines_up << "E" << std::flush;
    is_updating.clear(std::memory_order_release);
}

int main() {
    std::string filename = "image.jpg";
    Image image(filename);
    std::cout 
        << std::format("Loaded {0}: {1}x{2}x{3}", filename, image.width, image.height, image.channels)
        << std::endl; 

    double k_from = 0;
    double k_to = 7;
    double k_step = 0.01;

    int i_count = (k_to - k_from)/k_step + 1;
    
    int thread_count = 5;
    int i_per_thread = i_count/thread_count;
    std::vector< std::thread > threads;


    for (int t=0; t<thread_count; t++) {
        start_thread_statistics(t, 0, 0);
    }

    std::this_thread::sleep_for( std::chrono::milliseconds(1000) );

    for (int t=0; t<thread_count; t++) {
        int i_from = t*i_per_thread;
        int i_to;
        if ( t == thread_count-1) {
            i_to = i_count;
        } else {
            i_to = (t+1)*i_per_thread;
        }
        threads.push_back( 
            std::thread(
                generate_images,
                thread_count-1,
                t,
                image,
                i_from,
                i_to,
                k_step
            )
        );
    }

    for (auto &thread: threads) {
        thread.join();
    }
    
    return 0;
}