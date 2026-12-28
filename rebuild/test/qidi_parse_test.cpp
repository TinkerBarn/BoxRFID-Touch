#include "../src/services/qidi_parse.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
using namespace boxrfid;
int main(int argc, char** argv) {
  std::string cfg = "[fila1]\nfilament=PLA\ntype=PLA\nmin_temp=190\nmax_temp=240\nbox_min_temp=\nbox_max_temp=30\n"
    "[fila9]\nfilament=\ntype=\nmin_temp=\n[colordict]\n24=#00ffaa\n[vendor_list]\n1=QIDI\n255=Test\n";
  std::unique_ptr<Catalog> next;
  assert(parseCatalog(cfg.data(), cfg.size(), next) == CfgResult::Ok);
  activateCatalog(std::move(next));
  assert(qidiCfgColorAt(0)->id == 24 && qidiCfgVendor(255) && !qidiCfgMaterial(9));
  for (auto bad : {cfg + "1=QIDI", cfg + "[colordict]", cfg + "[fila10]\ntype=PLA", cfg + "[fila1]"}) {
    assert(!qidiCfgValidate(bad.data(), bad.size()));
    assert(qidiCfgMaterial(1)->boxMax == 30);
  }
  for (int i=1; i<argc; ++i) {
    std::ifstream input(argv[i], std::ios::binary);
    std::string file((std::istreambuf_iterator<char>(input)), {});
    assert(qidiCfgValidate(file.data(), file.size()));
    assert(parseCatalog(file.data(), file.size(), next)==CfgResult::Ok);
    activateCatalog(std::move(next));
    auto n = qidiCfgMaterialCatalog().count;
    std::cout << argv[i] << ": " << int(n) << " materials, " << int(qidiCfgColorCount())
              << " colors, " << int(qidiCfgVendorCount()) << " vendors, PLA box max " << qidiCfgMaterial(1)->boxMax << "\n";
    assert(n && qidiCfgColorCount()==24 && qidiCfgVendorCount()==2 && !qidiCfgMaterial(9));
  }
}
