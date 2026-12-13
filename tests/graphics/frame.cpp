#include "frame.h"
#include <cassert>
using namespace rrxx::graphics;
int main() {
    Warmup warm;
    for (int ms : {2200, 61, 38, 28, 13, 8, 9}) assert(!warm.sample(ms));
    assert(warm.sample(10));
    assert(warm.sample(24)); // timeouts now count towards the failure budget
    Timeline t;
    assert(t.begin(1) && t.reset);
    assert(!t.begin(2));
    assert(!t.finish(1,1,1,true)); // warmup
    assert(t.begin(3) && t.reset);
    assert(t.finish(3,2,2,true));
    assert(t.begin(4) && !t.reset);
    assert(!t.finish(5,3,3,true)); // late
    assert(t.begin(6) && t.reset);
    assert(!t.finish(6,4,UINT64_MAX,true));
    assert(!t.finish(6,4,4,false));
    assert(!t.finish(6,4,4,true));
    assert(t.begin(9) && t.reset);
    assert(!t.finish(9,5,5,true,2));
    assert(!t.delivered || t.delivered==1);
    assert(!proven("",Model::Fp16));
    assert(!proven("DLSSFeatureDx12::InitDLSS _CreateFeature result: NVSDK_NGX_Result_Success",Model::Signed));
}
