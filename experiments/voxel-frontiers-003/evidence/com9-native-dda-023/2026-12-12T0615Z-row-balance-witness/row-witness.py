from pathlib import Path
p=Path("cavern/native_dda_witness.cpp").read_text()
p=p.replace(' for(unsigned y=0;y<240;++y){\n  const float', ' for(unsigned y=0;y<240;++y){\n  uint64_t work=0,shape=0;\n  const float')
p=p.replace('   hash(hits,unsigned(h.hit));','   work+=h.steps;shape+=checks;\n   hash(hits,unsigned(h.hit));')
p=p.replace('hash(hits,checks);\n  }','hash(hits,checks);\n  }\n  std::cerr<<frames<<\',\'<<y<<\',\'<<work<<\',\'<<shape<<\'\\n\';')
assert p.count('work+=h.steps')==p.count('std::cerr<<frames')==1
Path('/tmp/w0615/witness.cpp').write_text(p)
