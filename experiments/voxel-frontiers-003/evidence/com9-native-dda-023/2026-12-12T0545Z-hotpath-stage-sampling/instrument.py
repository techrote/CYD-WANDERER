from pathlib import Path
s=Path("cavern/cavern.cpp").read_text()
prefix='''#include <chrono>
#include <cstdio>
struct Profile {
 unsigned long long n=0, ray=0, shade=0, empty=0;
 ~Profile(){std::fprintf(stderr,"samples=%llu ray_ns=%llu shade_ns=%llu empty_ns=%llu\\n",n,ray,shade,empty);}
};
static Profile profile;
using PC=std::chrono::steady_clock;
static unsigned long long ns(PC::duration t){return std::chrono::duration_cast<std::chrono::nanoseconds>(t).count();}
'''
a='    RayHit hit{};\n    if(certified){'
b='    total+=hit.steps;maximum=std::max(maximum,hit.steps);'
c='    const bool gouraud=f.vertexLight_'
d='    if(edges){\n     const auto index=EdgeWitnessBase'
assert all(s.count(k)==1 for k in (a,b,c,d))
s=s.replace(a,'''    const bool sample = native && !portrait && ((unsigned(px)+unsigned(py)*173u)&127u)==43u;
    PC::time_point t0,t1,t2;
    if(sample){ t0=PC::now();t1=PC::now();profile.empty+=ns(t1-t0); }
'''+a)
s=s.replace(b,'    if(sample){ t2=PC::now();profile.ray+=ns(t2-t1); }\n'+b)
s=s.replace(c,'    if(sample)t1=PC::now();\n'+c)
s=s.replace(d,'    if(sample){ profile.shade+=ns(PC::now()-t1);++profile.n; }\n'+d)
Path("/tmp/c090545/measure.cpp").write_text(prefix+s)
