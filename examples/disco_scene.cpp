#include "DiscoScene.h"
#include "camera.h"
#include "framebuffer.h"
#include <png.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _OPENMP
#include <omp.h>
#endif

// Command-line options use the same spelling as the existing examples.
// A small independent parser also supports the disco-specific options.
int main(int argc,char** argv) {
    try {
        int width=640,height=400,rpp=4,depth=6,cpus=4;
        double exposure=1.35;
        std::string output="disco_scene.png";
        disco::Settings settings;
        for(int i=1;i<argc;++i) {
            std::string arg=argv[i];
            auto value=[&]() -> std::string {
                if(++i>=argc) throw std::runtime_error("Missing value for "+arg);
                return argv[i];
            };
            if(arg=="--width") width=std::stoi(value());
            else if(arg=="--height") height=std::stoi(value());
            else if(arg=="--rpp") rpp=std::stoi(value());
            else if(arg=="--numcpus") cpus=std::stoi(value());
            else if(arg=="--recursionDepth") depth=std::stoi(value());
            else if(arg=="--outputfile") output=value();
            else if(arg=="--rows") settings.rows=std::stoi(value());
            else if(arg=="--volumeSteps") settings.volumeSteps=std::stoi(value());
            else if(arg=="--haze") settings.haze=std::stod(value());
            else if(arg=="--rotation") settings.rotation=std::stod(value());
            else if(arg=="--exposure") exposure=std::stod(value());
            else if(arg=="--no-caustics") settings.caustics=false;
            else if(arg=="--no-volume") { settings.volume=false; settings.haze=0; }
            else if(arg=="--no-glass") settings.glass=false;
            else if(arg=="--help") {
                std::cout<<"disco_scene options:\n"
                    "--width N --height N --rpp N --numcpus N --recursionDepth N\n"
                    "--outputfile FILE --rows N --volumeSteps N --haze X\n"
                    "--rotation DEGREES --exposure X --no-caustics --no-volume --no-glass\n";
                return 0;
            } else throw std::runtime_error("Unknown option: "+arg);
        }
        if(!settings.volume) settings.haze=0;
        if(width<1||height<1||width>8192||height>8192||rpp<1||rpp>1024||
           depth<1||depth>12||cpus<1||settings.rows<6||settings.rows>64||
           settings.volumeSteps<1||settings.volumeSteps>1024||
           !std::isfinite(settings.haze)||settings.haze<0||settings.haze>1||
           !std::isfinite(exposure)||exposure<=0||!std::isfinite(settings.rotation))
            throw std::runtime_error("Invalid render settings");
        auto start=std::chrono::steady_clock::now();
        disco::DiscoScene scene(settings);
        std::cout<<"Shapes: "<<scene.shapeCount()<<" | Mirror tiles: "<<scene.mirrorCount()
                 <<" | Reflected photon beams: "<<scene.beamCount()<<std::endl;
        Framebuffer framebuffer(width,height);
        // Camera is inside the room, looking toward the back wall and ball.
        point eye(0,2.95,6.65);
        PerspectiveCamera camera(eye,point(0,3.0,-1.4)-eye,
            1.75,1.75*height/width,1.0,width,height);
        int n=static_cast<int>(std::sqrt(static_cast<double>(rpp)));
        bool stratified=n*n==rpp;
#ifdef _OPENMP
        omp_set_dynamic(0);
        omp_set_num_threads(cpus);
#pragma omp parallel for schedule(dynamic,1)
#endif
        for(int y=0;y<height;++y) {
            std::mt19937 rng(12345u+static_cast<unsigned>(y));
            std::uniform_real_distribution<double> jitter(0.0,1.0);
            for(int x=0;x<width;++x) {
                vec3 sum;
                for(int s=0;s<rpp;++s) {
                    double dx=stratified?(s%n+jitter(rng))/n:jitter(rng);
                    double dy=stratified?(s/n+jitter(rng))/n:jitter(rng);
                    sum+=scene.trace(camera.generateRay(x+dx,y+dy),depth);
                }
                framebuffer.setPixel(x,y,sum/rpp);
            }
        }
        // HDR exponential tone mapping followed by gamma correction.
        // PNG's bytes are only produced after the floating-point render.
        std::vector<unsigned char> pixels(static_cast<size_t>(width)*height*3);
        auto channel=[&](double x) {
            double mapped=1-std::exp(-exposure*std::max(0.0,x));
            return static_cast<unsigned char>(255*std::pow(mapped,1/2.2)+.5);
        };
        for(int y=0;y<height;++y) for(int x=0;x<width;++x) {
            vec3 c=framebuffer.getPixel(x,y);
            size_t index=(static_cast<size_t>(y)*width+x)*3;
            for(int k=0;k<3;++k) pixels[index+k]=channel(c[k]);
        }
        // libpng is already a dependency of the course project.
        png_image image{}; image.version=PNG_IMAGE_VERSION;
        image.width=width; image.height=height; image.format=PNG_FORMAT_RGB;
        if(!png_image_write_to_file(&image,output.c_str(),0,pixels.data(),0,nullptr)) {
            std::string message=image.message; png_image_free(&image);
            throw std::runtime_error("PNG write failed: "+message);
        }
        png_image_free(&image);
        std::cout<<"Wrote "<<output<<" ("<<width<<"x"<<height<<", "<<rpp<<" rpp) in "
                 <<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()
                 <<" seconds\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"Disco render error: "<<e.what()<<'\n'; return 1;
    }
}
