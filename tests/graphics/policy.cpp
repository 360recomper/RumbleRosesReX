#include "policy.h"
#include <cassert>
using namespace rrxx::graphics;
int main() {
  Request r{Mode::Dlaa, true};
  Adapter a{0x10de, 0x2684, true}, b{0x10de, 0x2b85, true};
  Inventory both{true,true,true};
  assert(resolve(r,a,both).model == Model::Fp16);
  assert(resolve(r,b,both).model == Model::Signed);
  assert(resolve(r,b,{true,true,false}).model == Model::None);
  assert(resolve(r,a,{true,false,true}).model == Model::None);
  assert(resolve(r,a,{true,false,false}).mode == Mode::Dlaa);
  assert(resolve(r,a,{}).mode == Mode::Off);
  assert(resolve(r,{0x1002,0,true},both).mode == Mode::Off);
  assert(resolve(r,{0x10de,0x2684,false},both).mode == Mode::Off);
  assert(resolve({Mode::Dlaa,false},a,both).model == Model::None);
  assert(resolve({},a,both).mode == Mode::Off);
  assert(!inspect(L"missing").fp16);
  assert(!inspect(L"missing").signedModel);
  if (auto path = getenv("TEST_GRAPHICS_ROOT")) {
    auto model=std::filesystem::path(path)/"models/fp16/nvngx_dlssnr.dll";
    if (validModel(model,Model::Signed,digest(model)) || validModel(model,Model::Fp16,"wrong")) return 1;
    assert(neuralProduct(std::filesystem::path(path)/"models/fp16/nvngx_dlssnr.dll"));
    assert(!neuralProduct(std::filesystem::path(path)/"host/nvngx_dlss.dll"));
    auto inv = inspect(path);
    assert(inv.base && inv.fp16 && !inv.signedModel);
  }
}
