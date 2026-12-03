#pragma once
#include "../src/amp_core.hpp"
#include "../src/catalogue.hpp"
#ifdef _WIN32
#include "../src/amp_gpu.hpp"
#endif
#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace qftmain {
inline bool runMainTests(std::ostream& out,const std::filesystem::path& package={}) {
    bool pass=true;int checks=0;
    auto check=[&](bool ok,const char* name){++checks;if(!ok){pass=false;out<<"QFT_MAIN_FAIL="<<name<<'\n';}};
    const auto entries=catalogue::builtins();
    check(entries.size()==506,"registered_count_506");
    check(uiBankBase(1)==0&&uiBankBase(5)==0&&uiBankBase(6)==5&&uiBankBase(10)==5&&
          uiBankBase(11)==10&&uiBankBase(15)==10&&uiBankBase(16)==15&&uiBankBase(20)==15&&
          uiBankBase(21)==20&&uiBankBase(25)==20&&uiBankBase(26)==25&&uiBankBase(30)==25&&
          uiBankBase(31)==30&&uiBankBase(35)==30&&uiBankBase(36)==35&&uiBankBase(45)==40&&
          uiBankBase(46)==45&&uiBankBase(50)==45&&uiBankBase(51)==50&&uiBankBase(55)==50&&uiBankBase(56)==55&&
          uiBankBase(60)==55&&uiBankBase(61)==60&&uiBankBase(65)==60,"qft_ui_bank_partition");
    bool bankSlots=true;
    for(int g=1;g<=FieldCount;++g)for(int slot=0;slot<UiBankSize;++slot) {
        const int selected=uiGenerationForSlot(g,slot);
        bankSlots=bankSlots&&uiBankBase(selected)==uiBankBase(g)&&selected>=1&&selected<=FieldCount;
    }
    check(bankSlots,"qft_ui_slot_preserves_selected_bank");
    check(uiNextGeneration(1)==2&&uiNextGeneration(5)==1&&uiNextGeneration(6)==7&&
          uiNextGeneration(10)==6&&uiNextGeneration(11)==12&&uiNextGeneration(15)==11&&
          uiNextGeneration(16)==17&&uiNextGeneration(20)==16&&uiNextGeneration(21)==22&&
          uiNextGeneration(25)==21&&uiNextGeneration(26)==27&&uiNextGeneration(30)==26&&
          uiNextGeneration(31)==32&&uiNextGeneration(35)==31&&
          uiNextGeneration(36)==37&&uiNextGeneration(40)==36&&
          uiNextGeneration(41)==42&&uiNextGeneration(45)==41&&
          uiNextGeneration(46)==47&&uiNextGeneration(50)==46&&
          uiNextGeneration(51)==52&&uiNextGeneration(55)==51&&
          uiNextGeneration(56)==57&&uiNextGeneration(60)==56&&
          uiNextGeneration(61)==62&&uiNextGeneration(65)==61,"qft_ui_cycle_preserves_selected_bank");
    check(uiGenerationForSlot(6,0)==6&&uiGenerationForSlot(6,4)==10&&
          uiGenerationForSlot(11,0)==11&&uiGenerationForSlot(11,4)==15&&
          uiGenerationForSlot(16,0)==16&&uiGenerationForSlot(16,4)==20&&
          uiGenerationForSlot(21,0)==21&&uiGenerationForSlot(21,4)==25&&
          uiGenerationForSlot(26,0)==26&&uiGenerationForSlot(26,4)==30&&
          uiGenerationForSlot(31,0)==31&&uiGenerationForSlot(31,4)==35&&
          uiGenerationForSlot(36,0)==36&&uiGenerationForSlot(36,4)==40&&
          uiGenerationForSlot(41,0)==41&&uiGenerationForSlot(41,4)==45&&
          uiGenerationForSlot(46,0)==46&&uiGenerationForSlot(46,4)==50&&
          uiGenerationForSlot(51,0)==51&&uiGenerationForSlot(51,4)==55&&
          uiGenerationForSlot(56,0)==56&&uiGenerationForSlot(56,4)==60&&
          uiGenerationForSlot(61,0)==61&&uiGenerationForSlot(61,4)==65,
          "qft_ui_no_fallback_to_original_five");
    if(entries.size()>=506)for(int g=1;g<=qftmain::FieldCount;++g){
        const auto& e=entries[std::size_t(440+g)];
        check(e.id==stableId(g)&&e.family==26&&e.generation==g,"appended_identity");
    }
    if(!package.empty()){
        std::vector<std::string> warnings;
        const auto loaded=catalogue::load(package/"renderers",&warnings);
        check(warnings.empty()&&loaded.size()==506,"descriptor_load");
        bool ordered=loaded.size()==entries.size();
        if(ordered)for(std::size_t i=0;i<entries.size();++i)
            ordered=ordered&&loaded[i].id==entries[i].id&&loaded[i].family==entries[i].family&&loaded[i].generation==entries[i].generation;
        check(ordered,"descriptor_order_preserves_441");
    }
    auto s=amp::defaults(26,1);check(valid(s),"valid_default");
    s.c={.23,-.17};s.alpha={.043,.61};s.seed={.92,.13};s.iterations=7;
    s.spectralD=17;s.spectralWeight=2.5;s.bands=1.7;s.method=1;s.orbitMode=1;s.preset=-1;
    s.cameras[0]={.1,-.2,4.6};s.cameras[1]={-.2,.3,5.1};s.cameras[2]={.7,.8,6.2};
    s.displayExposure=1.13;
    s.qftColorCycles=1.7;s.qftColorShift=.31;s.qftColorSaturation=1.25;
    s.qftColorGamma=1.4;s.qftColorBlack=.08;s.qftColorWhite=.91;
    s.qftDrivePhase=.37;s.qftLinearGain=1.45;s.qftQuadraticGain=.62;
    s.qftPoleGain=1.28;s.qftStepRelaxation=.83;s.qftIncrementPhase=-.24;
    s.qftSourceGain=.2;s.qftSourcePhase=.3;s.qftCubicGain=.08;s.qftCubicPhase=-.4;
    s.qftConjugateGain=.15;s.qftConjugatePhase=.6;
    s.qftDomainRotation=.28;s.qftDomainScale=1.35;s.qftDomainAspect=.72;
    s.qftDomainShear=-.33;s.qftRadialPower=1.4;s.qftAngularTwist=1.7;
    const auto p=phaseSettings(s);
    check(p.anchor==s.c&&p.epsilon==.043&&p.q==.61&&p.rho==.92&&p.dt==.13&&p.iterations==7&&
        p.escapeRadius==17&&p.memoryTime==2.5&&p.matchedStep&&p.continuousMemory&&
        p.drivePhase==.37&&p.linearGain==1.45&&p.quadraticGain==.62&&p.poleGain==1.28&&
        p.stepRelaxation==.83&&p.incrementPhase==-.24&&p.sourceGain==.2&&p.sourcePhase==.3&&
        p.cubicGain==.08&&p.cubicPhase==-.4&&p.conjugateGain==.15&&p.conjugatePhase==.6&&
        p.domainRotation==.28&&
        p.domainScale==1.35&&p.domainAspect==.72&&p.domainShear==-.33&&
        p.radialPower==1.4&&p.angularTwist==1.7,"state_parameter_routing");
    check(valid(s),"custom_preset_minus_one");
    check(std::abs(qft::phaseRho(p)-std::exp(-.13/2.5))<1e-15,"matched_memory_mapping");
    const auto visual=settings(s,98,65,false).view;
    check(visual.colorCycles==1.7&&visual.colorShift==.31&&visual.colorSaturation==1.25&&
        visual.colorGamma==1.4&&visual.colorBlack==.08&&visual.colorWhite==.91,"visual_parameter_routing");
    {
        auto neutral=amp::defaults(26,1);const auto neutralCfg=settings(neutral,64,40,false);
        bool exactNoOp=true,changedPixels=false;
        auto graded=neutral;graded.qftColorCycles=2.25;graded.qftColorShift=.4;
        graded.qftColorSaturation=1.45;graded.qftColorGamma=.72;
        graded.qftColorBlack=.06;graded.qftColorWhite=.9;
        const auto gradedCfg=settings(graded,64,40,false);
        for(int y=0;y<40;y+=5)for(int x=0;x<64;x+=7){
            const auto z=qftmain::world(neutral.cameras[0],x+.5,y+.5,64,40);
            const auto raw=qft::render_detail::phaseAt(z,x>=32?1:0,neutralCfg);
            exactNoOp=exactNoOp&&qft::render_detail::gradePhasePixel(raw,neutralCfg.view)==raw;
            changedPixels=changedPixels||qft::render_detail::gradePhasePixel(raw,gradedCfg.view)!=raw;
        }
        check(exactNoOp,"neutral_visual_grade_byte_identity");
        check(changedPixels,"visual_grade_modifies_nontrivial_pixels");
        qft::RenderRequest request;request.width=48;request.height=31;
        request.settings=neutralCfg;request.settings.view.camera={0,0,1.3};
        qft::Renderer cached;cached.setThreadLimit(2);
        const auto basePixels=cached.render(request).pixels;
        request.settings.view=gradedCfg.view;request.settings.view.camera={0,0,1.3};
        const auto changedFromCache=cached.render(request).pixels;
        qft::Renderer freshRenderer;freshRenderer.setThreadLimit(2);
        const auto changedFresh=freshRenderer.render(request).pixels;
        check(basePixels!=changedFromCache&&changedFromCache==changedFresh,
            "renderer_cache_visual_grade_invalidation");
    }
    {
        auto neutral=amp::defaults(26,1);neutral.iterations=6;neutral.alpha.real(.09);
        auto shaped=neutral;shaped.qftDrivePhase=.41;shaped.qftLinearGain=1.35;
        shaped.qftQuadraticGain=.7;shaped.qftPoleGain=1.22;
        shaped.qftStepRelaxation=.78;shaped.qftIncrementPhase=-.31;
        const auto neutralMap=qft::portrait({.32,-.18},0,phaseSettings(neutral));
        const auto shapedMap=qft::portrait({.32,-.18},0,phaseSettings(shaped));
        check(neutralMap.z!=shapedMap.z,"kick_shaping_changes_finite_map");
        qft::RenderRequest request;request.width=48;request.height=31;
        request.settings=settings(neutral,request.width,request.height,false);
        request.settings.view.camera={0,0,1.3};qft::Renderer cached;cached.setThreadLimit(2);
        const auto basePixels=cached.render(request).pixels;
        request.settings=settings(shaped,request.width,request.height,false);
        request.settings.view.camera={0,0,1.3};const auto changedFromCache=cached.render(request).pixels;
        qft::Renderer freshRenderer;freshRenderer.setThreadLimit(2);
        const auto changedFresh=freshRenderer.render(request).pixels;
        check(basePixels!=changedFromCache&&changedFromCache==changedFresh,
            "renderer_cache_kick_shaping_invalidation");
    }
    {
        auto neutral=amp::defaults(26,1);neutral.iterations=6;neutral.alpha.real(.09);
        auto channels=neutral;channels.qftSourceGain=.2;channels.qftSourcePhase=.3;
        channels.qftCubicGain=.08;channels.qftCubicPhase=-.4;
        channels.qftConjugateGain=.15;channels.qftConjugatePhase=.6;
        const auto neutralMap=qft::portrait({.32,-.18},0,phaseSettings(neutral));
        const auto channelMap=qft::portrait({.32,-.18},0,phaseSettings(channels));
        check(neutralMap.z!=channelMap.z,"operator_channels_change_finite_map");
        qft::RenderRequest request;request.width=48;request.height=31;
        request.settings=settings(neutral,request.width,request.height,false);
        request.settings.view.camera={0,0,1.3};qft::Renderer cached;cached.setThreadLimit(2);
        const auto basePixels=cached.render(request).pixels;
        request.settings=settings(channels,request.width,request.height,false);
        request.settings.view.camera={0,0,1.3};const auto changedFromCache=cached.render(request).pixels;
        qft::Renderer freshRenderer;freshRenderer.setThreadLimit(2);
        const auto changedFresh=freshRenderer.render(request).pixels;
        check(basePixels!=changedFromCache&&changedFromCache==changedFresh,
            "renderer_cache_operator_channel_invalidation");
    }
    {
        auto neutral=amp::defaults(26,1);neutral.iterations=6;neutral.alpha.real(.09);
        const qft::C seed{.32,-.18};
        check(qft::phaseDomainSeed(seed,phaseSettings(neutral))==seed,
            "neutral_domain_seed_bit_identity");
        auto shaped=neutral;shaped.qftDomainRotation=.38;shaped.qftDomainScale=1.35;
        shaped.qftDomainAspect=.7;shaped.qftDomainShear=-.4;
        shaped.qftRadialPower=1.25;shaped.qftAngularTwist=1.6;
        check(qft::phaseDomainSeed(seed,phaseSettings(shaped))!=seed,
            "domain_shaping_changes_initial_label");
        qft::RenderRequest request;request.width=48;request.height=31;
        request.settings=settings(neutral,request.width,request.height,false);
        request.settings.view.camera={0,0,1.3};qft::Renderer cached;cached.setThreadLimit(2);
        const auto basePixels=cached.render(request).pixels;
        request.settings=settings(shaped,request.width,request.height,false);
        request.settings.view.camera={0,0,1.3};const auto changedFromCache=cached.render(request).pixels;
        qft::Renderer freshRenderer;freshRenderer.setThreadLimit(2);
        const auto changedFresh=freshRenderer.render(request).pixels;
        check(basePixels!=changedFromCache&&changedFromCache==changedFresh,
            "renderer_cache_domain_shaping_invalidation");
    }
    for(int width:{97,98}){
        const int height=65,left=width/2;
        const auto cfg=settings(s,width,height,false);
        for(int x:{0,left-1,left,left+1,width-1})for(int y:{0,31,64}){
            const int mode=x>=left?1:0,pane=mode?width-left:left,local=mode?x-left:x;
            const auto a=qftmain::world(s.cameras[0],x+.5,y+.5,width,height);
            const auto b=qft::worldAt(cfg.view.camera,local,y,pane,height);
            check(std::abs(a-b)<2e-14,"paired_coordinate_parity");
        }
    }
    const auto temporary=std::filesystem::temp_directory_path()/
        ("fraktalfaktur_qft28_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".view");
    for(int g=1;g<=qftmain::FieldCount;++g){
        s.generation=g;
        amp::writeView(temporary,s);const auto loaded=amp::readView(temporary);
        std::ostringstream a,b;writeView(a,s);writeView(b,loaded);
        check(a.str()==b.str()&&loaded.preset==-1,"version29_roundtrip");
        const auto sc=amp::scene(loaded);check(sc.state.family==26,"scene_dispatch");
        qft::RenderRequest r;r.width=38;r.height=25;r.settings=settings(s,r.width,r.height,false);
        qft::Renderer renderer;renderer.setThreadLimit(2);
        const auto frame=renderer.render(r);
        bool same=frame.pixels.size()==std::size_t(r.width)*r.height;
        int maximumError=0;
        if(same)for(int y=0;y<r.height;++y)for(int x=0;x<r.width;++x){
            const auto aPixel=amp::pixel(x,y,r.width,r.height,sc),bPixel=frame.pixels[std::size_t(y)*r.width+x];
            for(int shift:{0,8,16})maximumError=std::max(maximumError,
                std::abs(int((aPixel>>shift)&255)-int((bPixel>>shift)&255)));
        }
        check(same&&maximumError<=1,"main_cpu_palette_and_pane_parity");
        const auto at=qftmain::world(s.cameras[0],2.5,3.5,r.width,r.height);
        const auto cfg=settings(s,r.width,r.height,false);
        const auto direct=qft::render_detail::gradePhasePixel(qft::render_detail::phaseAt(at,0,cfg),cfg.view);
        check((amp::pack(amp::renderColor(at,sc))&0xffffffu)==(direct&0xffffffu),"coordinate_evaluator_palette");
        std::uint32_t sumR=0,sumG=0,sumB=0;
        for(double oy:{.25,.75})for(double ox:{.25,.75}){
            const auto v=qft::render_detail::phaseAt(qftmain::world(s.cameras[0],2+ox,3+oy,r.width,r.height),0,cfg);
            sumR+=(v>>16)&255;sumG+=(v>>8)&255;sumB+=v&255;
        }
        const auto averaged=0xff000000u|(((sumR+2)/4)<<16)|(((sumG+2)/4)<<8)|((sumB+2)/4);
        const auto expected=qft::render_detail::gradePhasePixel(averaged,cfg.view);
        check(amp::pixel(2,3,r.width,r.height,sc,2)==expected,"hq_sample_average_then_visual_grade");
        const auto stopped=renderer.render(r,[]{return true;});
        check(stopped.pixels.empty(),"cancellation");
    }
    auto rejected=[&](const std::string& text){
        std::ofstream f(temporary);f<<text;f.close();
        try{(void)amp::readView(temporary);return false;}catch(const std::exception&){return true;}
    };
    std::ostringstream serialized;writeView(serialized,s);const std::string clean=serialized.str();
    check(rejected(clean+"gain 1\n"),"duplicate_rejected");
    check(rejected(clean+"trajectory 1\n"),"unknown_rejected");
    auto replace=[&](std::string from,std::string to){auto value=clean;const auto pos=value.find(from);if(pos!=std::string::npos)value.replace(pos,from.size(),to);return value;};
    check(rejected(replace("model qft_phaseflow","model other")),"wrong_model_rejected");
    check(rejected(replace("stable_id qft_sub_half_step_defect","stable_id qft_memory")),"wrong_identity_rejected");
    check(rejected(replace("math_revision 10","math_revision 11")),"wrong_math_revision_rejected");
    // An older view cannot claim a new QFT generation introduced by v29.
    std::string forged28=replace("FRAKTALFAKTUR_VIEW 29","FRAKTALFAKTUR_VIEW 28");
    const auto revisionAt=forged28.find("math_revision 10");
    if(revisionAt!=std::string::npos)forged28.replace(revisionAt,std::string("math_revision 10").size(),"math_revision 9");
    check(rejected(forged28),"version28_rejects_unregistered_new_generation");
    check(rejected(replace("schema_revision 6","schema_revision 7")),"wrong_schema_revision_rejected");
    check(rejected(replace("iterations 7","iterations 0")),"zero_iterations_rejected");
    check(rejected(replace("q 0.60999999999999999","q 1")),"q_boundary_rejected");
    check(rejected(replace("gain 1.7\n","")),"missing_field_rejected");
    check(rejected(replace("epsilon 0.042999999999999997","epsilon nan")),"nonfinite_rejected");
    auto invalid=s;invalid.alpha.imag(1);check(!valid(invalid),"direct_invalid_q");
    invalid=s;invalid.iterations=0;check(!valid(invalid),"direct_invalid_n");
    invalid=s;invalid.qftColorCycles=0;check(!valid(invalid),"direct_invalid_color_cycles");
    invalid=s;invalid.qftColorBlack=.7;check(!valid(invalid),"direct_invalid_color_levels");
    invalid=s;invalid.qftDrivePhase=qft::Pi+.01;check(!valid(invalid),"direct_invalid_drive_phase");
    invalid=s;invalid.qftLinearGain=2.01;check(!valid(invalid),"direct_invalid_linear_gain");
    invalid=s;invalid.qftQuadraticGain=-.01;check(!valid(invalid),"direct_invalid_quadratic_gain");
    invalid=s;invalid.qftPoleGain=std::numeric_limits<double>::quiet_NaN();check(!valid(invalid),"direct_invalid_pole_gain");
    invalid=s;invalid.qftStepRelaxation=2.01;check(!valid(invalid),"direct_invalid_step_relaxation");
    invalid=s;invalid.qftIncrementPhase=-qft::Pi-.01;check(!valid(invalid),"direct_invalid_increment_phase");
    invalid=s;invalid.qftSourceGain=1.01;check(!valid(invalid),"direct_invalid_source_gain");
    invalid=s;invalid.qftSourcePhase=qft::Pi+.01;check(!valid(invalid),"direct_invalid_source_phase");
    invalid=s;invalid.qftCubicGain=.51;check(!valid(invalid),"direct_invalid_cubic_gain");
    invalid=s;invalid.qftCubicPhase=-qft::Pi-.01;check(!valid(invalid),"direct_invalid_cubic_phase");
    invalid=s;invalid.qftConjugateGain=-.01;check(!valid(invalid),"direct_invalid_conjugate_gain");
    invalid=s;invalid.qftConjugatePhase=std::numeric_limits<double>::quiet_NaN();check(!valid(invalid),"direct_invalid_conjugate_phase");
    invalid=s;invalid.qftDomainRotation=qft::Pi+.01;check(!valid(invalid),"direct_invalid_domain_rotation");
    invalid=s;invalid.qftDomainScale=.24;check(!valid(invalid),"direct_invalid_domain_scale");
    invalid=s;invalid.qftDomainAspect=4.01;check(!valid(invalid),"direct_invalid_domain_aspect");
    invalid=s;invalid.qftDomainShear=2.01;check(!valid(invalid),"direct_invalid_domain_shear");
    invalid=s;invalid.qftRadialPower=3.01;check(!valid(invalid),"direct_invalid_radial_power");
    invalid=s;invalid.qftAngularTwist=-8.01;check(!valid(invalid),"direct_invalid_angular_twist");
    for(int i=0;i<4;++i){auto selected=s;preset(selected,i);check(valid(selected)&&selected.generation==qftmain::FieldCount&&selected.preset==i&&
        selected.qftColorCycles==s.qftColorCycles&&selected.qftColorShift==s.qftColorShift&&
        selected.qftColorBlack==s.qftColorBlack&&selected.qftColorWhite==s.qftColorWhite&&
        selected.qftDrivePhase==s.qftDrivePhase&&selected.qftLinearGain==s.qftLinearGain&&
        selected.qftQuadraticGain==s.qftQuadraticGain&&selected.qftPoleGain==s.qftPoleGain&&
        selected.qftStepRelaxation==s.qftStepRelaxation&&selected.qftIncrementPhase==s.qftIncrementPhase&&
        selected.qftSourceGain==s.qftSourceGain&&selected.qftSourcePhase==s.qftSourcePhase&&
        selected.qftCubicGain==s.qftCubicGain&&selected.qftCubicPhase==s.qftCubicPhase&&
        selected.qftConjugateGain==s.qftConjugateGain&&selected.qftConjugatePhase==s.qftConjugatePhase&&
        selected.qftDomainRotation==s.qftDomainRotation&&selected.qftDomainScale==s.qftDomainScale&&
        selected.qftDomainAspect==s.qftDomainAspect&&selected.qftDomainShear==s.qftDomainShear&&
        selected.qftRadialPower==s.qftRadialPower&&selected.qftAngularTwist==s.qftAngularTwist,
        "preset_contract");}
    auto legacy=amp::defaults(25,1);amp::writeView(temporary,legacy);
    const auto old=amp::readView(temporary);
    check(old.family==25&&old.generation==1&&old.alpha==legacy.alpha&&old.c==legacy.c,"legacy_version18_roundtrip");
    std::error_code ignored;std::filesystem::remove(temporary,ignored);
#ifdef _WIN32
    amp::Renderer native;native.init(true,2);
    s.generation=1;s.displayExposure=1;const auto sc=amp::scene(s);
    std::vector<std::uint32_t> result;
    std::atomic<std::uint64_t> revision{3};
    check(native.render(sc,38,25,25./38,1,result,&revision,3),"native_main_dispatch");
    check(result.size()==950&&result[3*38+2]==amp::pixel(2,3,38,25,sc),"native_main_pixel_parity");
    check(native.currentBackend(sc,38).find("CPU")!=std::string::npos,"native_cpu_backend_label");
    check(native.cpuWorkerCount()<=2,"native_thread_limit");
    check(native.render(sc,38,25,25./38,2,result,&revision,3)&&result[3*38+2]==amp::pixel(2,3,38,25,sc,2),"native_hq_dispatch");
    check(!native.render(sc,38,25,25./38,1,result,&revision,4),"native_cancel_dispatch");
#endif
    out<<"QFT_MAIN_TEST="<<(pass?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';
    return pass;
}
} // namespace qftmain
