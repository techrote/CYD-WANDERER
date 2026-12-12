from pathlib import Path
p=Path('cavern/cavern.cpp').read_text()
needle='   for(int px=0;px<int(f.width_);++px){'
bind='''   static constexpr auto nativeU=[]{
    std::array<float,320> a{};
    for(int x=0;x<320;++x)a[x]=(x+.5f-160.f)/220.f;
    return a;
   }();
'''
assert p.count(needle)==1
p=p.replace(needle,bind+needle)
old='portrait?portraitU:(px+.5f-f.width_*.5f)/(native?220.f:110.f)'
assert p.count(old)==1
p=p.replace(old,'portrait?portraitU:(native&&f.width_==320?nativeU[px]:(px+.5f-f.width_*.5f)/(native?220.f:110.f))')
# Deliberately corrupt a representative native-column ray for rejection control.
if __import__('sys').argv[-1]=='negative':
    p=p.replace('    return a;\n   }();','    a[160]+=.025f;return a;\n   }();',1)
Path('cavern/u_candidate.cpp').write_text(p)
