#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
enum class Owner { Free, Projecting, Ready, Dma, QuarantinedWorker, QuarantinedDma };
struct Slot {
 Owner owner=Owner::Free;
 uint32_t gen=0;
 bool writable() const {return owner==Owner::Free;}
 uint32_t begin(){assert(writable());owner=Owner::Projecting;return ++gen;}
 bool projectDone(uint32_t tag){if(tag!=gen)return false;
  if(owner==Owner::Projecting){owner=Owner::Ready;return true;}
  if(owner==Owner::QuarantinedWorker){owner=Owner::Free;return true;}
  return false;
 }
 bool submit(){if(owner!=Owner::Ready)return false;owner=Owner::Dma;return true;}
 bool timeout(){if(owner==Owner::Projecting)owner=Owner::QuarantinedWorker;
  else if(owner==Owner::Dma)owner=Owner::QuarantinedDma;else return false;return true;
 }
 bool dmaDone(uint32_t tag){if(tag!=gen||(owner!=Owner::Dma&&owner!=Owner::QuarantinedDma))return false;
  owner=Owner::Free;return true;
 }
};
int main(){
 Slot slots[2]; auto &a=slots[0],&b=slots[1];
 auto g=a.begin();assert(a.projectDone(g)&&a.submit()&&a.dmaDone(g));assert(a.writable());
 g=a.begin();assert(a.timeout()&&!a.writable()&&!a.submit()&&!a.projectDone(g-1));
 auto j=b.begin();assert(b.projectDone(j)&&b.submit()&&b.dmaDone(j));assert(!a.writable());
 assert(a.projectDone(g)&&a.writable());
 auto k=a.begin();assert(!a.projectDone(g));assert(a.projectDone(k)&&a.submit());
 assert(a.timeout()&&!a.writable()&&!a.dmaDone(g)&&!a.projectDone(k));
 assert(a.dmaDone(k)&&a.writable());assert(!a.dmaDone(k));
 // Missing completion forever: neither timed-out slot can be reused. Subsequent
 // frames must be skipped and input serviced; do not queue a third request.
 auto v=a.begin();assert(a.timeout());auto w=b.begin();assert(b.projectDone(w)&&b.submit()&&b.timeout());
 for(int tick=0;tick<1000;++tick) assert(!a.writable()&&!b.writable());
 assert(!a.projectDone(v-1)&&!b.dmaDone(w-1));
 std::printf("PASS normal; late worker; late DMA; stale and duplicate completions; dual permanent-loss quarantine; slot=%zu bytes (host metadata only)\n",sizeof(Slot));
}
