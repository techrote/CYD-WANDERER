from pathlib import Path
src=Path("cavern/native_dda_witness.cpp").read_text()
src=src.replace('static unsigned frames, samples, services, collisions;', '''static unsigned frames, samples, services, collisions;
static int V,G,R,T;
static uint64_t rays[7][4][4][3][3]{}, steps[7][4][4][3][3]{}, checks_n[7][4][4][3][3]{}, tested[7][4][4][3][3]{}, miss[7][4][4][3][3]{};
''')
needle='   hash(hits,unsigned(h.hit));'
assert src.count(needle)==1
src=src.replace(needle,'''   unsigned bucket=h.steps<8?0:h.steps<24?1:2;
   ++rays[V][G][R][T][bucket];
   steps[V][G][R][T][bucket]+=h.steps;
   checks_n[V][G][R][T][bucket]+=checks;
   tested[V][G][R][T][bucket]+=checks!=0;
   miss[V][G][R][T][bucket]+=!h.hit;
'''+needle)
src=src.replace('  c.reset();check','  V=view;G=geo;R=range==12?0:range==32?1:range==64?2:3;\n  c.reset();check')
src=src.replace('   if(n==0||n==23||n==59)frame','   T=n==0?0:n==23?1:2;\n   if(n==0||n==23||n==59)frame')
src=src.replace(' if(!bench)std::cout<<',''' if(!bench){
 std::cerr<<"view,geometry,range,pose,steps_bucket,rays,steps,shape_checks,shape_touched,misses\\n";
 unsigned ranges[4]={12,32,64,128};
 for(int v=0;v<7;v++)for(int g=0;g<4;g++)for(int r=0;r<4;r++)for(int t=0;t<3;t++)
 for(int k=0;k<3;k++)std::cerr<<v<<','<<g<<','<<ranges[r]<<','<<t<<','<<k<<','<<rays[v][g][r][t][k]<<','<<steps[v][g][r][t][k]<<','<<checks_n[v][g][r][t][k]<<','<<tested[v][g][r][t][k]<<','<<miss[v][g][r][t][k]<<'\\n';
 }
 if(!bench)std::cout<<''')
Path('/tmp/w0600/census.cpp').write_text(src)
