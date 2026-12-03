#include "frk_extra_catalogue.hpp"
#include "catalogue.hpp"
#include "new_nse_tests.hpp"
#include "feff_a_tests.hpp"
#include "a_ten_tests.hpp"
#include "borel_ten_tests.hpp"
#include "a48_a_tests.hpp"
#include "a48_b_tests.hpp"
#include "a48_c_tests.hpp"
#include "a48_d_tests.hpp"
#include "gauge_new_tests.hpp"
#include "nse_b_ten_tests.hpp"
#include "nse_b_next_tests.hpp"
#include "torus_cross_ten_tests.hpp"
#include "id20_a_tests.hpp"
#include "id20_b_tests.hpp"
#include "broad_a_tests.hpp"
#include "broad_b_tests.hpp"
#include "a_dagger_evans_ten_tests.hpp"
#include "nse_b_cross_transport_tests.hpp"
#include "controls_engine_tests.hpp"
#include "exposure_cache_tests.hpp"
#include "jet_quality_tests.hpp"
#include "clown_a_tests.hpp"
#include "clown_b_tests.hpp"
#include "clown_c_tests.hpp"
#include "clown_controls_tests.hpp"
#include "a_dagger_five_tests.hpp"
#include "a_dagger_five_controls_tests.hpp"
#include "cf2_a_tests.hpp"
#include "cf2_b_tests.hpp"
#include "cf2_c_tests.hpp"
#include "cf2_control_tests.hpp"
#include "cf3_a_tests.hpp"
#include "cf3_b_tests.hpp"
#include "cf3_c_tests.hpp"
#include "cf3_d_tests.hpp"
#include "cf3_control_tests.hpp"
#include <cassert>
#include <iostream>
#include <thread>
#include <vector>
#include <array>
#include <cstdint>
#include <iomanip>
#include <set>

namespace frk_extra_tests {
using namespace frk_extra;
static bool close(C a,C b,double tol=1e-8){return std::abs(a-b)<=tol*(1.+std::abs(b));}
static uint64_t fold(uint64_t v,uint32_t x) {return (v^x)*1099511628211ull;}
static uint64_t image_hash(int driver,int threads) {
  // Newer special-function families can require guarded adaptive quadrature.
  // Use a compact parity grid for them so the mandatory Windows startup
  // self-test remains practical; existing coverage remains unchanged.
  const int width=driver>=190 ? 24 : 96,height=driver>=190 ? 16 : 64;
  Params p;p.iterations=driver>=190 ? 12 : 48;p.lambda=.21;
  // The identity candidates use kappa in [.1,2.5]. Exercise their actual
  // finite portraits rather than obtaining equal hashes from cutoff pixels.
  if(driver>=276 && driver<276+id20_count) {
    p.auxiliary=.5;p.gauge_phase=C(driver<286 ? 0. : 1.5,0.);
  }
  if(driver>=296 && driver<296+broad_count) {
    const auto& s=broad_spec(driver-296);p.lambda=s.lambda;p.auxiliary=s.aux_default;
    p.julia_c=C(s.c_real,s.c_imag);p.julia=s.default_plane==1;p.iterations=64;
  }
  std::vector<uint32_t> rgba(size_t(width*height));
  std::vector<std::thread> workers;
  for(int k=0;k<threads;++k){
    workers.emplace_back([&,k] {
      for(int y=k;y<height;y+=threads){
        for(int x=0;x<width;++x){
          C pixel(-2.+4.*(x+.5)/width,-1.5+3.*(y+.5)/height);
          rgba[size_t(y*width+x)]=color(evaluate(driver,pixel,p),0,driver);
        }
      }
    });
  }
  for(auto &w:workers)w.join();
  uint64_t h=14695981039346656037ull;
  for(auto v:rgba)h=fold(h,v);
  return h;
}
inline bool run(std::ostream& out) {
  bool all_ok=true;
  int checks=0;
  auto test=[&](bool ok,const char *msg) {
    ++checks;
    if(!ok){out<<"SELF_TEST_FAIL=EXTRA CHECK="<<checks<<" SUBJECT="<<msg<<"\n";all_ok=false;}
  };
  test(driver_count==423,"exact candidate count");
  // The integrated extension now occupies drivers 18..440. Retain an explicit
  // check of both ends so a future catalogue-extension error is observable.
  test(first_driver==18 && last_driver==440,"base catalogue untouched / IDs noncolliding");
  test(names.size()==std::size_t(driver_count) && algebra.size()==std::size_t(driver_count),"metadata complete");
  {
    Mat A=cayley_commutator(0.37);
    test(std::abs(A.a*A.d-A.b*A.c)>1e-6,"commutator invertible");
    test(finite(apply(A,C(.2,.3))),"Cayley map finite");
    test(std::abs(apply(A,C(.2,.3))-C(.2,.3))>1e-4,"nontrivial commutator");
    Mat B{C(1.,0.),C(.23,.17),C(.23,-.17),C(1.,0.)};
    C z(.3,-.2);
    test(close(apply(inverse_projective(B),apply(B,z)),z),"projective inverse");
  }
  {
    State s; s.z=C(.3,.7);s.c=C(-.2,.13);s.previous=0;
    C v=frk_extra::cayley(std::conj(s.z),C(.28,.22));
    test(close(step(19,s,0.).z,v*v+s.c),"antiholomorphic Cayley algebra");
    State t=s;t.previous=C(.2,.1);
    test(std::abs(step(20,s,.42).z-step(20,t,.42).z)>1e-5,"memory depends on lagged state");
  }
  for(int j=0;j<5;++j){
    C r(spectral_root(j),0.);
    test(close(spectral_newton(r+C(1e-6,1e-6)),r,1e-6),"spectral Newton exact finite roots");
  }
  test(close(halley(C(1.,0.),0.),C(1.,0.)),"Halley fixed quintic root");
  test(close(halley(C(2.,0.),0.),C(2.,0.)-C(2.*31.*80./(2.*80.*80.-31.*160.),0.)),"Halley algebra explicit");
  for(int n=0;n<=100;++n){
    double desired=(n%2==0)? n*.5:(3*n+1)*.5;
    test(close(collatz(C(n,0.),0.),C(desired,0.),1e-9),"entire Collatz agrees at integer inputs");
  }
  for(C z: {C(.35,.42), C(1.1,5.4),C(-.6,.2)}){
    C d;C f=eta9(z,&d),eps(1e-6,0.);
    C fd=(eta9(z+eps)-eta9(z-eps))/(2e-6);
    test(finite(f) && close(d,fd,2e-5),"finite eta9 analytic derivative");
  }
  for(C z:{C(0.,0.),C(.3,.7),C(-.5,.33),C(2.,1.)}) {
    C fp=3.*z*z-3.,fpp=6.*z,fppp=6.;
    C formula=divide(fppp,fp)-1.5*divide(fpp,fp)*divide(fpp,fp);
    test(close(schwarzian(z),formula,1e-8),"exact cubic Schwarzian derivative");
  }
  {
    Params p;p.lambda=.65;p.iterations=1;p.julia=true;
    const auto o=evaluate(28,C(-1.,0.),p);
    test(!o.converged && o.iterations==1,"angular small residual alone is not convergence");
  }
  {
    // These are semantic checks, independent of image hash parity.
    C next; const C c(-.5,.25);
    test(new_ten::step(0,C(0.,0.),c,.25,next) && close(next,c), "zeta5 resolvent normalization at zero");
    test(new_ten::step(1,C(0.,0.),c,.25,next) && close(next,c), "tricorn resolvent normalization at zero");
    test(!new_ten::step(0,C(1.,0.),c,.25,next), "resolvent pole classified");
    test(!new_ten::step(4,C(1.,0.),c,.25,next), "Euler product pole classified");
    test(new_ten::step(6,C(1.,2.),c,.25,next) && close(next,C(1.,2.)*C(1.,2.)+c), "wedge boundary zero fold");
    test(new_ten::step(6,C(1.,0.),c,.25,next) && close(next,C(1.,0.)+c+C(.5,0.)), "wedge interior fold");
    const auto singular=evaluate(32,C(1.,0.),Params{});
    test(singular.pole && color(singular)==0xffff00ffu, "pole has dedicated color");
    const auto state=amp::defaults(25,15);
    test(state.c==C(-.5,.25) && state.alpha==C(.25,0.) && state.plane==1, "new driver defaults");
  }
  {
    // Structural sanity checks operate on genuinely distinct state models.
    const C p(.2,.1), v(.5,0.), c(-.5,.25);
    C x=p,y=p-v/2.,z=2.*x*y-1.;
    const C invariant=x*x+y*y+z*z-2.*x*y*z-1.;
    const C nx=2.*x*y-z,ny=x,nz=y;
    test(close(invariant,v*v/4.), "Fricke spectral-slice invariant");
    test(close(nx*nx+ny*ny+nz*nz-2.*nx*ny*nz-1.,invariant), "Fricke invariant preserved");
    const auto trace=structural_five::evaluate(0,p,v,.25,2,64.);
    test(close(trace.final_z,p+v/2.), "Fibonacci trace map two-step state");
    C t=p;
    t=t*t+c;t=std::conj(t)*std::conj(t)+c;
    t=std::conj(t)*std::conj(t)+c;t=t*t+c;
    const auto driven=structural_five::evaluate(3,p,c,.25,4,64.);
    test(close(driven.final_z,t), "Thue-Morse first four symbols 0110");
    C ratio,next;
    test(structural_five::ktheta_transfer(C(0.,0.),ratio) && close(ratio,C(0.,0.)), "transfer vanishes at zero");
    test(structural_five::step(4,C(0.,0.),c,.25,next) && close(next,c), "transfer map at zero");
    test(structural_five::step(5,C(0.,0.),c,.25,next) && close(next,C(0.,0.)), "binary inverse IFS fixed point 0");
    test(structural_five::step(5,C(1.,0.),c,.25,next) && close(next,C(1.,0.)), "binary inverse IFS fixed point 1");
    const double contract=std::sqrt(2.)/6., translation=std::sqrt(26.)/6.;
    test(translation+contract*1.2<1.2, "binary IFS disk radius 6/5 is invariant");
    const auto outside=structural_five::evaluate(5,C(2.,0.),c,.25,5,64.);
    test(outside.escaped && outside.iterations==0, "binary IFS outside certified disk");
    C pp(1.,0.), qq(0.,0.);
    test(structural_five::normalize(pp,qq) && structural_five::chordal(pp,qq,pp,qq)<1e-12,
         "CP1 infinity is a valid projective point");
    const auto basepoint=structural_five::evaluate(1,C(0.,std::sqrt(1.25)),C(1.25,0.),.25,5,64.);
    test(basepoint.pole, "projective common-zero degeneration detected");
    const auto state=amp::defaults(25,25);
    test(state.c==C(.5,0.) && state.plane==1, "Fibonacci default potential");
  }
  {
    const C c(-.5,.25);C next;
    test(twenty_a::step(2,C(1.,0.),C(0.,0.),.25,next) && close(next,C(.5,0.)), "quartic Newton exact step");
    C z(0.,0.),w(0.,0.);
    test(twenty_b::advance(0,0,c,.25,z,w) && close(z,c) && close(w,C(0.,0.)), "Henon simultaneous step");
    const auto central=twenty_d::evaluate(0,C(.5,twenty_d::root3half/3.),c,.25,1,64.);
    test(central.escaped, "Sierpinski central gap exits");
    const auto vertex=twenty_d::evaluate(0,C(0.,0.),c,.25,4,64.);
    test(!vertex.escaped && vertex.iterations==4, "Sierpinski vertex remains");
    const auto gauss=evaluate(67,C(.25,0.),Params{});
    test(gauss.field && !gauss.escaped, "Gaussian finite itinerary reaches field renderer");
    const auto b=amp::defaults(25,36), cavity=amp::defaults(25,42), proj=amp::defaults(25,43);
    test(b.c==C(.2,.1) && cavity.c==C(.2,.05) && cavity.alpha==C(1.,0.) && proj.alpha==C(1.4,0.), "structural twenty model-specific defaults");
  }
  {
    // Cross-family semantic checks, including CP1 infinity and exact digits.
    forty_b::State state;bool singular=false;
    test(forty_b::advance(0,0,C(0.,0.),1.,state,singular) && close(state.x,C(0.,0.)) && !singular, "Duffing zero fixed state");
    const auto movingPole=forty_b::evaluate(2,C(0.,2.),C(.2,.1),.25,4,64.);
    test(movingPole.pole && movingPole.iterations==0, "moving pole detected");
    test(close(forty_c::spectral_cubic(C(0.,0.),.5,C(0.,0.)),C(-.5,0.)), "triangle characteristic cubic at zero");
    const auto cp1=forty_c::evaluate(2,C(1.,0.),C(1.,0.),0.,1,64.);
    test(!cp1.pole && std::abs(cp1.final_z)>1e10, "projective infinity remains valid");
    test(forty_d::rudin_sign(0)==1 && forty_d::rudin_sign(3)==-1 && forty_d::rudin_sign(7)==1, "Rudin-Shapiro signs");
    test(forty_d::mobius_table()[1]==1 && forty_d::mobius_table()[2]==-1 && forty_d::mobius_table()[4]==0 && forty_d::mobius_table()[6]==1, "Mobius prefix");
    test(forty_d::valuation_two(1)==0 && forty_d::valuation_two(8)==3, "dyadic valuations");
    const auto gap=forty_d::evaluate(0,C(.5,.5),C(0.,0.),0.,2,64.);
    test(gap.escaped, "carpet central square removed");
    const auto tri=amp::defaults(25,57),duff=amp::defaults(25,56);
    test(tri.c==C(.2,.1) && duff.c==C(0.,0.) && duff.alpha==C(1.,0.), "forty model defaults");
  }
  {
    const C zero(0.,0.);
    const auto ship=sixty_a::evaluate(0,zero,zero,.25,3,64.);
    test(!ship.escaped && !ship.pole && ship.iterations==3 && close(ship.final_z,zero), "Burning Ship seed and parameter");
    const auto exp=sixty_a::evaluate(1,zero,C(-1.,.2),1.,1,64.);
    test(close(exp.final_z,C(0.,.2)), "exponential Julia one step");
    const auto cheb=sixty_a::evaluate(3,zero,zero,.25,1,64.);
    test(close(cheb.final_z,C(-.25,0.)), "Chebyshev quotient at zero");
    const auto sineRoot=sixty_a::evaluate(2,C(sixty_a::pi,0.),zero,0.,2,64.);
    const auto rationalRoot=sixty_a::evaluate(4,C(1.,0.),zero,0.,2,64.);
    const auto degenerate=sixty_a::evaluate(4,C(1.,0.),C(1.,0.),0.,2,64.);
    test(sineRoot.converged && rationalRoot.converged && degenerate.pole, "Newton roots and degenerate rational map");
    const auto coupled=sixty_b::evaluate(0,C(.1,.2),C(.2,.1),1.,2,64.);
    test(coupled.pole && coupled.iterations==0, "coupled Newton singular Jacobian");
    Params p;p.iterations=2;p.julia_c=zero;
    const auto fingerprint=evaluate(95,zero,p);
    test(fingerprint.field && std::abs(fingerprint.value-.75)<1e-12, "binary fingerprint field dispatch");
    const double r=std::sqrt((15.-2.*std::sqrt(30.))/35.);
    test(std::abs(sixty_c::gram_poly(C(r,0.)))<1e-10, "Gram polynomial root");
    const auto removable=sixty_c::evaluate(0,zero,zero,0.,1,64.);
    test(!removable.pole, "zero-coupling logdet pole is removable");
    test(sixty_d::paper_sign(1)==1 && sixty_d::paper_sign(3)==-1 && sixty_d::paper_sign(6)==-1, "paperfolding signs");
    test(sixty_d::stern_table()[0]==0 && sixty_d::stern_table()[1]==1 && sixty_d::stern_table()[3]==2, "Stern prefix");
    test(!sixty_d::primes()[1] && sixty_d::primes()[2] && !sixty_d::primes()[4] && sixty_d::primes()[5], "prime prefix");
    const auto gap=sixty_d::evaluate(0,C(.5,.5),zero,.25,2,64.);
    test(gap.escaped, "forbidden ternary central gap");
    const auto e=amp::defaults(25,72), n=amp::defaults(25,76), resonance=amp::defaults(25,79);
    test(e.c==C(-1.,.2) && e.alpha==C(1.,0.) && n.c==C(.2,.1) && resonance.c==C(-.05,0.), "sixty model defaults");
  }
  {
    Params p;p.iterations=30;
    for(int driver=first_driver;driver<=last_driver;++driver){
      C z(-.13,.23);
      Params actual=p;
      if(driver>=276 && driver<276+id20_count) {
        actual.auxiliary=.5;actual.gauge_phase=C(driver<286 ? 0. : 1.5,0.);
      }
      if(driver>=296 && driver<296+broad_count) {
        const auto& s=broad_spec(driver-296);actual.lambda=s.lambda;actual.auxiliary=s.aux_default;
        actual.julia_c=C(s.c_real,s.c_imag);actual.julia=s.default_plane==1;
      }
      Result o=evaluate(driver,z,actual);
      if(driver>=296 && driver<296+broad_count) {
        int usable=0;std::set<uint32_t> shades;
        if(driver>=326) {
          // New candidates must expose their actual default view, including its
          // camera, prepared parameters, iteration budget and bailout.
          const auto defaultState=amp::defaults(25,driver-17);
          const auto defaultScene=amp::scene(defaultState);
          const auto& camera=defaultState.cameras[defaultState.plane];
          for(int y=0;y<12;++y)for(int x=0;x<18;++x) {
            const C pixel=amp::world(camera,x+.5,y+.5,18,12);
            const auto sample=evaluate(driver,pixel,defaultScene.extraParams);
            if(!sample.cutoff && !sample.pole)++usable;
            shades.insert(color(sample,0,driver));
          }
        } else {
          // Preserve the legacy326 fixture grid and budget exactly.
          actual.iterations=64;
          for(int y=0;y<12;++y)for(int x=0;x<18;++x) {
            const C pixel(-2.+4.*(x+.5)/18.,-1.5+3.*(y+.5)/12.);
            const auto sample=evaluate(driver,pixel,actual);
            if(!sample.cutoff && !sample.pole)++usable;
            shades.insert(color(sample,0,driver));
          }
        }
        if(usable==0 || shades.size()<=1)
          out<<"DEFAULT_PORTRAIT_FAIL DRIVER="<<driver<<" COLORS="<<shades.size()<<" USABLE="<<usable<<'\n';
        test(usable>0 && shades.size()>1,"broad default portrait contains varied valid pixels");
      }
      if(driver>=276 && driver<276+id20_count)
        test(o.field && !o.cutoff && std::isfinite(o.value),"identity candidate finite field dispatch");
      test(o.iterations>=0 && o.iterations<=p.iterations,"iteration count finite");
      test(o.field||o.escaped||o.converged||o.pole||o.cutoff||o.iterations==p.iterations || (driver>=32 && driver<=41 && new_ten::is_newton(driver-32) && (!finite(o.final_z) || std::abs(o.final_z)>2e4)),"event classification");
      test((color(o)&0xff000000u)==0xff000000u,"color fully opaque");
      uint64_t serial=image_hash(driver,1),parallel=image_hash(driver,4);
      test(serial==parallel,"deterministic parallel CPU render");
      out<<"DRIVER="<<driver<<" NAME=\""<<names[driver-first_driver]<<"\" CPU_PARITY="
         <<(serial==parallel?"PASS":"FAIL")<<" HASH=0x"<<std::hex<<serial<<std::dec<<"\n";
    }
  }
  {
    const auto loaded=catalogue::load("renderers");
    const auto required=catalogue::builtins();
    const std::size_t expected=std::size_t(first_driver+driver_count+qftmain::FieldCount);
    test(loaded.size()==expected,"catalogue includes legacy and QFT builtins");
    for(const auto& entry:required) {
      const auto found=std::find_if(loaded.begin(),loaded.end(),[&](const catalogue::Entry& e){
        return e.id==entry.id && e.family==entry.family && e.generation==entry.generation;
      });
      test(found!=loaded.end(),"registered builtin identity present");
    }
    out<<"EXTRA_CATALOGUE_EXPECTED="<<expected<<" ACTUAL="<<loaded.size()<<"\n";
  }
  for(int i=1;i<=driver_count;++i) {
    const auto s=amp::defaults(25,i);
    auto scene=amp::scene(s);
    test(scene.state.family==25 && scene.gardenData!=nullptr,"merged base family/scene");
    const auto color=amp::renderColor(C(.07,.11),scene);
    test(std::isfinite(color[0])&&std::isfinite(color[1])&&std::isfinite(color[2]),"merged CPU colour evaluator");
    const auto name=amp::formula(s);
    test(!name.empty(),"merged formula");
    // Regression: view version 17 belongs exclusively to the family-25 drivers.
    // Preserve compatibility with all preceding view versions.
    try {
      const auto temp=std::filesystem::temp_directory_path() /
          ("fraktalfaktur-v186-extra-"+std::to_string(i)+".view");
      amp::writeView(temp,s);
      const auto back=amp::readView(temp);
      std::error_code ec;std::filesystem::remove(temp,ec);
      test(back.family==25 && back.generation==i && back.plane==s.plane &&
          std::abs(back.alpha-s.alpha)<1e-12 && back.iterations==s.iterations,
          "v17 native view round-trip");
    } catch(const std::exception& error) {
      out<<"VIEW_ROUNDTRIP_FAIL="<<i<<" ERROR="<<error.what()<<'\n';
      test(false,"v17 native view round-trip");
    }
  }
  for(int generation=9;generation<=driver_count;++generation)for(int preset=0;preset<4;++preset) {
    auto state=amp::defaults(25,generation);amp::preset(state,preset);
    try {
      const auto path=std::filesystem::temp_directory_path()/"fraktalfaktur-hilbert-preset.view";
      amp::writeView(path,state);const auto back=amp::readView(path);
      std::filesystem::remove(path);
      test(back.generation==generation && back.plane==state.plane && back.alpha==state.alpha,
           "Hilbert presets survive view round-trip");
    } catch(const std::exception& e) {
      out<<"HILBERT_PRESET_FAIL="<<generation<<" PRESET="<<preset<<" ERROR="<<e.what()<<'\n';
      test(false,"Hilbert presets survive view round-trip");
    }
  }
  {
    auto state=amp::defaults(25,122);state.alpha=C(-8.,0.);
    try {
      const auto path=std::filesystem::temp_directory_path()/"fraktalfaktur-nse-logtau-bound.view";
      amp::writeView(path,state);const auto back=amp::readView(path);
      std::filesystem::remove(path);
      test(back.generation==122 && back.alpha==state.alpha,"D log-tau lower bound view round-trip");
    } catch(const std::exception& e) {
      out<<"NSE_LOGTAU_ROUNDTRIP_FAIL="<<e.what()<<'\n';
      test(false,"D log-tau lower bound view round-trip");
    }
  }
  for(int generation : {126,127}) for(double order : {2.,12.}) {
    auto state=amp::defaults(25,generation);state.alpha=C(order,0.);
    try {
      const auto path=std::filesystem::temp_directory_path()/"fraktalfaktur-a-order-bound.view";
      amp::writeView(path,state);const auto back=amp::readView(path);
      std::filesystem::remove(path);
      test(back.generation==generation && back.alpha==state.alpha,"A order bound view round-trip");
    } catch(const std::exception& e) {
      out<<"A_ORDER_ROUNDTRIP_FAIL="<<generation<<" ORDER="<<order<<" ERROR="<<e.what()<<'\n';
      test(false,"A order bound view round-trip");
    }
  }
  {
    auto state=amp::defaults(25,126);state.alpha=C(12.,0.);
    amp::preset(state,1);test(state.alpha==C(12.,0.),"A zoom preset preserves derivative order");
  }
  out<<"EXTRA_CORE_TEST="<<(all_ok?"PASS":"FAIL")<<" CHECKS="<<checks<<"\n";
  int subsuites=0;
  // Evaluate each suite before aggregating so an earlier failure never skips it.
  auto suite=[&](bool passed) {++subsuites;all_ok=passed && all_ok;};
  suite(new_nse_tests::run(out));
  suite(feff_a_tests::run(out));
  suite(a_ten_tests::run(out));
  suite(borel_ten_tests::run(out));
  suite(a48_a_tests::run(out));
  suite(a48_b_tests::run(out));
  suite(a48_c_tests::run(out));
  suite(a48_d_tests::run(out));
  suite(gauge_new_tests::run(out));
  suite(nse_b_ten_tests::run(out));
  suite(nse_b_next_tests::run(out));
  suite(torus_cross_ten_tests::run(out));
  suite(id20_a_tests::run(out));
  suite(id20_b_tests::run(out));
  suite(broad_a_tests::run(out));
  suite(broad_b_tests::run(out));
  suite(a_dagger_evans_ten_tests::run(out));
  suite(nse_b_cross_transport_tests::run(out));
  suite(controls_engine_tests::run(out));
  suite(exposure_cache_tests::run(out));
  suite(jet_quality_tests::run(out));
  suite(clown_a_tests::run(out));
  suite(clown_b_tests::run(out));
  suite(clown_c_tests::run(out));
  suite(clown_controls_tests::run(out));
  suite(a_dagger_five_tests::run(out));
  suite(a_dagger_five_controls_tests::run(out));
  suite(cf2_a_tests::run(out));
  suite(cf2_b_tests::run(out));
  suite(cf2_c_tests::run(out));
  suite(cf2_control_tests::run(out));
  suite(cf3_a_tests::run(out));
  suite(cf3_b_tests::run(out));
  suite(cf3_c_tests::run(out));
  suite(cf3_d_tests::run(out));
  suite(cf3_control_tests::run(out));
  // This result covers core checks and every suite; sub-suite check counts are
  // reported by those suites and are not part of CORE_CHECKS.
  out<<"EXTRA_INTEGRATION_TEST="<<(all_ok?"PASS":"FAIL")
     <<" CORE_CHECKS="<<checks<<" SUBSUITES="<<subsuites<<"\n";
  return all_ok;
}
} // namespace frk_extra_tests
