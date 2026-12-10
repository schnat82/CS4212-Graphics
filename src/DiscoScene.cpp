#include "DiscoScene.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace disco {
namespace {
constexpr double pi = 3.14159265358979323846;
constexpr double eps = 0.0001;
constexpr double inf = std::numeric_limits<double>::infinity();
const point ballCenter(0, 4.75, -1.4);
constexpr double ballRadius = 0.87;
vec3 reflect(vec3 d, vec3 n) { return d - 2.0 * dot(d,n) * n; }
vec3 normalized(vec3 v) { return unit_vector(v); }
Mat mat(Kind k, vec3 c, vec3 e = vec3(), double ior = 1.5) {
    return std::make_shared<Material>(k,c,e,ior);
}
vec3 transmittance(vec3 absorption, double d) {
    return vec3(std::exp(-absorption.x()*d), std::exp(-absorption.y()*d),
                std::exp(-absorption.z()*d));
}
// Schlick Fresnel, Snell refraction and total internal reflection.
bool refract(vec3 d, vec3 n, double eta, double& F, vec3& t) {
    double c = std::clamp(-dot(d,n),0.0,1.0);
    double s2 = eta*eta*(1.0-c*c);
    double r0 = (1.0-eta)/(1.0+eta); r0 *= r0;
    F = r0 + (1.0-r0)*std::pow(1.0-c,5.0);
    if(s2 >= 1.0) { F = 1.0; return false; }
    t = normalized(eta*d + (eta*c-std::sqrt(1.0-s2))*n);
    return true;
}
// Compact, normalized circular kernel: integral over a disk is one.
double kernel(double d2, double radius) {
    double q = d2/(radius*radius);
    return q < 1.0 ? 2.0*(1.0-q)/(pi*radius*radius) : 0.0;
}
}

double Spotlight::falloff(const point& p) const {
    vec3 d = p-position;
    if(d.length_squared() < eps*eps) return 0.0;
    double t = std::clamp((dot(normalized(d),direction)-outerCos)/
                          (innerCos-outerCos),0.0,1.0);
    return t*t*(3.0-2.0*t);
}

DiscoScene::DiscoScene(const Settings& settings) : options(settings) {
    buildRoom(); buildFloor(); buildBall(); buildLights();
    root = std::make_shared<BVHNode>(objects);
    buildBeams(); buildGrid();
}
void DiscoScene::triangle(point a, point b, point c, const Mat& m) {
    auto t = std::make_shared<Triangle>(a,b,c);
    t->setShader(m); objects.push_back(t);
}
// u and v are half-edge vectors; cross(u,v) gives the outward normal.
void DiscoScene::quad(point c, vec3 u, vec3 v, const Mat& m) {
    point a=c-u-v, b=c+u-v, d=c-u+v, e=c+u+v;
    triangle(a,b,e,m); triangle(a,e,d,m);
}
void DiscoScene::box(point lo, point hi, const Mat& m) {
    point c=(lo+hi)/2.0; vec3 h=(hi-lo)/2.0;
    vec3 x(h.x(),0,0), y(0,h.y(),0), z(0,0,h.z());
    quad(c+x,y,z,m); quad(c-x,z,y,m);
    quad(c+y,z,x,m); quad(c-y,x,z,m);
    quad(c+z,x,y,m); quad(c-z,y,x,m);
}
void DiscoScene::sphere(point c, double radius, const Mat& m) {
    auto s=std::make_shared<Sphere>(c,radius);
    s->setShader(m); objects.push_back(s);
}
bool DiscoScene::hit(const ray& r, double maxT, HitRecord& h) const {
    return maxT > eps && root->intersect(r,eps,maxT,h);
}
bool DiscoScene::visible(point p, point target) const {
    vec3 delta=target-p; double d=delta.length();
    if(d < 3*eps) return true;
    vec3 dir=delta/d; HitRecord h{};
    return !hit(ray(p+eps*dir,dir),d-2*eps,h);
}

void DiscoScene::buildRoom() {
    Mat wall=mat(Kind::Diffuse,vec3(.24,.25,.32));
    Mat floor=mat(Kind::Diffuse,vec3(.12,.13,.16));
    Mat ceiling=mat(Kind::Diffuse,vec3(.16,.17,.23));
    quad(point(0,0,0),vec3(0,0,7),vec3(7,0,0),floor);
    quad(point(0,7.5,0),vec3(7,0,0),vec3(0,0,7),ceiling);
    quad(point(0,3.75,-7),vec3(7,0,0),vec3(0,3.75,0),wall);
    quad(point(0,3.75,7),vec3(0,3.75,0),vec3(7,0,0),wall);
    quad(point(-7,3.75,0),vec3(0,3.75,0),vec3(0,0,7),wall);
    quad(point(7,3.75,0),vec3(0,0,7),vec3(0,3.75,0),wall);
    // Recessed-looking wall panels and low-profile framing.
    Mat trim=mat(Kind::Diffuse,vec3(.065,.075,.105));
    for(int i=-3;i<=3;++i) {
        double x=i*2.0;
        box(point(x-.025,.35,-6.98),point(x+.025,7.12,-6.92),trim);
        double z=i*2.0;
        box(point(-6.98,.35,z-.025),point(-6.92,7.12,z+.025),trim);
        box(point(6.92,.35,z-.025),point(6.98,7.12,z+.025),trim);
    }
    // Suspension rod and ceiling mount.
    box(point(-.035,ballCenter.y()+ballRadius,ballCenter.z()-.035),
        point(.035,7.48,ballCenter.z()+.035),trim);
    box(point(-.23,7.36,ballCenter.z()-.23),
        point(.23,7.49,ballCenter.z()+.23),trim);
}

void DiscoScene::buildBall() {
    Mat mirror=mat(Kind::Mirror,vec3(.94,.95,.97));
    Mat grout=mat(Kind::Diffuse,vec3(.075,.085,.105));
    // Dark core shows through the small gaps between the square mirrors.
    sphere(ballCenter,ballRadius-.022,grout);
    double step=pi/options.rows;
    double half=ballRadius*step*.455;
    double rotation=options.rotation*pi/180.0;
    for(int i=0;i<options.rows;++i) {
        double theta=(i+.5)*step;
        int count=std::max(3,static_cast<int>(std::round(
                          2.0*pi*std::sin(theta)/step)));
        for(int j=0;j<count;++j) {
            double phi=2*pi*(j+0.5*(i%2))/count+rotation;
            vec3 n(std::sin(theta)*std::cos(phi),std::cos(theta),
                   std::sin(theta)*std::sin(phi));
            vec3 u(-std::sin(phi),0,std::cos(phi));
            vec3 v=cross(n,u);
            point c=ballCenter+ballRadius*n;
            quad(c,half*u,half*v,mirror);
            mirrors.push_back({c,n,4*half*half});
        }
    }
}

void DiscoScene::buildFloor() {
    const vec3 colors[]={{.10,.75,1.0},{1.0,.13,.60},{.12,1.0,.48},
                         {1.0,.67,.12},{.48,.20,1.0},{.10,.90,.92}};
    Mat housing=mat(Kind::Diffuse,vec3(.035,.04,.06));
    box(point(-4.9,.005,-5.9),point(4.9,.095,3.9),housing);
    for(int z=0;z<10;++z) for(int x=0;x<10;++x) {
        double cx=(x-4.5)*.96, cz=(z-4.5)*.96-1.0;
        vec3 tint=colors[(x+2*z+(z/3))%6];
        bool lit=(x*17+z*31+x*z*7)%100<72;
        // Panels beneath the glass are diffuse emitters, not merely
        // bright surface colors. Unlit panels retain a subtle tint.
        vec3 panel=tint*(lit?2.2:.055);
        Mat emitter=mat(Kind::Emissive,vec3(.04,.04,.04),panel);
        quad(point(cx,.105,cz),vec3(0,0,.433),vec3(.433,0,0),emitter);
        if(lit) floorLights.push_back({point(cx,.225,cz),tint*.32});
        // The material color stores absorption coefficients for glass.
        vec3 absorption=vec3(.12,.12,.12)+3.4*(vec3(1,1,1)-tint);
        Mat glass=options.glass ? mat(Kind::Glass,absorption)
                                : mat(Kind::Emissive,tint*.06,panel*.65);
        box(point(cx-.445,.126,cz-.445),point(cx+.445,.216,cz+.445),glass);
    }
}

void DiscoScene::buildLights() {
    const point positions[]={{-5.7,6.35,1.8},{5.7,6.35,1.8},
                             {-5.2,6.65,-5.7},{5.2,6.65,-5.7}};
    const vec3 colors[]={{.15,.43,1.0},{1.0,.10,.45},
                         {.16,1.0,.58},{1.0,.76,.31}};
    for(int i=0;i<4;++i) {
        vec3 d=normalized(ballCenter-positions[i]);
        lights.push_back({positions[i],d,colors[i],180.0,
                         std::cos(8*pi/180),std::cos(13*pi/180)});
        // Visible emissive fixture faces behind the mathematical source.
        vec3 u=normalized(cross(d,vec3(0,1,0))), v=cross(d,u);
        quad(positions[i]-.055*d,.25*u,.25*v,
             mat(Kind::Emissive,vec3(),colors[i]*6.0));
        quad(positions[i]-.075*d,.33*u,.33*v,
             mat(Kind::Diffuse,vec3(.06,.07,.09)));
    }
}

void DiscoScene::buildBeams() {
    for(const auto& l:lights) for(const auto& tile:mirrors) {
        vec3 delta=tile.center-l.position;
        double distance=delta.length(); vec3 d=delta/distance;
        double cosine=std::max(0.0,-dot(d,tile.normal));
        double f=l.falloff(tile.center);
        if(cosine<.035 || f<=0) continue;
        // Trace the incident ray: neighboring mirrors and the ball core
        // can block it. Verify that it actually reaches this tile.
        HitRecord first{};
        if(!hit(ray(l.position,d),distance+.001,first) ||
           (first.p-tile.center).length()>.002) continue;
        const Material* m=static_cast<const Material*>(first.shader.get());
        if(m->kind!=Kind::Mirror) continue;
        vec3 reflected=normalized(reflect(d,first.normal));
        HitRecord last{};
        if(!hit(ray(first.p+eps*reflected,reflected),40.0,last)) continue;
        // Intercepted flux = source irradiance * projected mirror area.
        // This is a deterministic bundle, not a random photon sample.
        vec3 power=l.color*(l.intensity*f*cosine*tile.area/(distance*distance));
        power=power*m->color*std::exp(-options.haze*distance);
        double length=(last.p-first.p).length();
        double radius=std::max(.045,std::sqrt(tile.area*cosine/pi));
        double endRadius=radius*(1+length/distance)+.025;
        vec3 n=last.normal;
        if(dot(n,reflected)>0) n=-n;
        beams.push_back({first.p,last.p,reflected,power,n,length,radius,endRadius});
    }
}

int DiscoScene::cellIndex(const point& p) const {
    int x=static_cast<int>(std::floor((p.x()+8)/cellSize));
    int y=static_cast<int>(std::floor((p.y()+.5)/cellSize));
    int z=static_cast<int>(std::floor((p.z()+8)/cellSize));
    if(x<0||x>=gridX||y<0||y>=gridY||z<0||z>=gridZ) return -1;
    return (y*gridZ+z)*gridX+x;
}
void DiscoScene::buildGrid() {
    cells.resize(gridX*gridY*gridZ);
    // Insert each beam into every cell touched by its expanded segment
    // bounds. Conservative insertion; exact distance checked at lookup.
    for(size_t i=0;i<beams.size();++i) {
        const auto& b=beams[i];
        int steps=std::max(1,static_cast<int>(std::ceil(b.length/.25)));
        double pad=b.endRadius*2.5+.13;
        for(int s=0;s<steps;++s) {
            point a=b.start+(b.length*s/steps)*b.direction;
            point c=b.start+(b.length*(s+1)/steps)*b.direction;
            int lo[3],hi[3]; const double off[]={8,.5,8};
            const int dims[]={gridX,gridY,gridZ};
            for(int k=0;k<3;++k) {
                lo[k]=std::max(0,static_cast<int>(std::floor((std::min(a[k],c[k])-pad+off[k])/cellSize)));
                hi[k]=std::min(dims[k]-1,static_cast<int>(std::floor((std::max(a[k],c[k])+pad+off[k])/cellSize)));
            }
            for(int y=lo[1];y<=hi[1];++y) for(int z=lo[2];z<=hi[2];++z)
                for(int x=lo[0];x<=hi[0];++x) {
                    auto& cell=cells[(y*gridZ+z)*gridX+x];
                    if(cell.empty()||cell.back()!=static_cast<int>(i)) cell.push_back(static_cast<int>(i));
                }
        }
    }
}

vec3 DiscoScene::direct(point p, vec3 n) const {
    vec3 E(.075,.080,.105); // Low ambient fill, not a GI calculation.
    for(const auto& l:lights) {
        vec3 d=l.position-p; double d2=d.length_squared();
        if(d2<eps) continue;
        double c=std::max(0.0,dot(n,d/std::sqrt(d2)));
        double f=l.falloff(p);
        if(c*f>0 && visible(p+eps*n,l.position))
            E+=l.color*(l.intensity*c*f*std::exp(-options.haze*std::sqrt(d2))/d2);
    }
    // Cheap area-light approximation for the underlit floor. The panels
    // themselves are traced through glass; this adds their diffuse spill.
    // Limit the evaluation to a stratified subset of panels for speed.
    for(size_t i=0;i<floorLights.size();i+=4) {
        const auto& l=floorLights[i]; vec3 delta=l.position-p;
        double d2=delta.length_squared(); if(d2<.03) continue;
        vec3 d=delta/std::sqrt(d2);
        double c=std::max(0.0,dot(n,d))*std::max(0.0,-d.y());
        if(c>0) E+=l.color*(4*c*std::exp(-options.haze*std::sqrt(d2))/(d2+.4));
    }
    return E;
}

vec3 DiscoScene::caustic(point p, vec3 n) const {
    vec3 E;
    if(!options.caustics) return E;
    int cell=cellIndex(p); if(cell<0) return E;
    for(int id:cells[cell]) {
        const auto& b=beams[id]; vec3 delta=p-b.end;
        if(dot(n,b.endNormal)<.90 || std::abs(dot(delta,b.endNormal))>.035) continue;
        double cosine=std::max(.04,-dot(b.direction,n));
        // The circular beam becomes an ellipse on an angled surface.
        double along=dot(delta,b.direction);
        double d2=std::max(0.0,delta.length_squared()-along*along);
        double k=kernel(d2,b.endRadius);
        if(k>0 && delta.length_squared()<6.25*b.endRadius*b.endRadius)
            E+=b.power*(cosine*k*std::exp(-options.haze*b.length));
    }
    return E;
}

vec3 DiscoScene::volume(const ray& r, double distance) const {
    vec3 L;
    if(!options.volume || options.haze<=0 || distance<=eps) return L;
    double sigmaT=options.haze, sigmaS=.85*sigmaT;
    // Keep the step small enough to resolve thin reflected light shafts.
    int count=std::max(1,static_cast<int>(std::ceil(distance*options.volumeSteps/12.0)));
    double ds=distance/count;
    for(int i=0;i<count;++i) {
        double t=(i+.5)*ds; point p=r.at(t); vec3 E;
        int cell=cellIndex(p);
        if(cell>=0) for(int id:cells[cell]) {
            const auto& b=beams[id]; vec3 delta=p-b.start;
            double s=dot(delta,b.direction);
            if(s<=0 || s>=b.length) continue;
            double rad=b.startRadius+(b.endRadius-b.startRadius)*s/b.length;
            double d2=std::max(0.0,delta.length_squared()-s*s);
            double k=kernel(d2,rad);
            if(k>0) E+=b.power*(3.0*k*std::exp(-sigmaT*s)); // Artistic beam visibility gain.
        }
        // Original spotlight cones: account for geometry blocking light.
        for(const auto& l:lights) {
            double f=l.falloff(p); if(f<=0) continue;
            double d2=(p-l.position).length_squared();
            if(d2>.02 && visible(p,l.position))
                E+=l.color*(l.intensity*f*std::exp(-sigmaT*std::sqrt(d2))/(d2+.25));
        }
        // Isotropic single scattering, integrated along the camera ray.
        L+=E*(sigmaS/(4*pi)*std::exp(-sigmaT*t)*ds);
    }
    return L;
}

vec3 DiscoScene::trace(const ray& r, int depth) const {
    return traceImpl(ray(r.origin(),normalized(r.direction())),depth,nullptr);
}
vec3 DiscoScene::traceImpl(const ray& r, int depth, const Material* inside) const {
    if(depth<=0) return vec3();
    HitRecord h{};
    if(!hit(r,inf,h)) return vec3(.003,.004,.008);
    const auto& m=*static_cast<const Material*>(h.shader.get());
    vec3 d=r.direction(), outward=h.normal;
    bool entering=dot(d,outward)<0;
    vec3 n=entering?outward:-outward;
    vec3 L;
    if(m.kind==Kind::Diffuse) {
        L=m.color*(direct(h.p,n)+caustic(h.p,n))/pi;
    } else if(m.kind==Kind::Emissive) {
        L=m.emission+m.color*direct(h.p,n)/pi;
    } else if(m.kind==Kind::Mirror) {
        vec3 rd=normalized(reflect(d,n));
        L=m.color*traceImpl(ray(h.p+eps*rd,rd),depth-1,inside);
        // Very small diffuse component gives the metal tile some body.
        L+=vec3(.045,.045,.050)*(direct(h.p,n)+caustic(h.p,n));
    } else {
        double F; vec3 td;
        double eta=entering?1.0/m.ior:m.ior;
        bool transmitted=refract(d,n,eta,F,td);
        vec3 rd=normalized(reflect(d,n));
        if(F>.001) L=F*traceImpl(ray(h.p+eps*rd,rd),depth-1,inside);
        if(transmitted && 1-F>.001)
            L+=(1-F)*.97*traceImpl(ray(h.p+eps*td,td),depth-1,entering?&m:nullptr);
        // Approximate frosted surface response to deposited light.
        if(entering) L+=.08*(direct(h.p,n)+caustic(h.p,n))/pi;
    }
    // Glass uses colored Beer-Lambert absorption. Air uses haze plus
    // single scattering. No air haze is evaluated inside solid glass.
    if(inside) return transmittance(inside->color,h.t)*L;
    double extinction=options.volume?options.haze:0.0;
    return std::exp(-extinction*h.t)*L+volume(r,h.t);
}
}