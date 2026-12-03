#pragma once
#include "../src/qft_render.hpp"
#include <ostream>
namespace qft {
inline bool runFieldTests(std::ostream& out) {
    RenderRequest r;r.width=97;r.height=65;r.stride=1;
    r.settings.view.model=Model::Phase;r.settings.view.useGpu=false;
    r.settings.phase.epsilon=.035;r.settings.phase.anchor={.3,-.1};
    r.settings.phase.iterations=12;
    bool pass=true;
    for(int v=0;v<qftmain::FieldCount;++v) {
        r.settings.view.observable=v;r.snapshot.phase={};r.settings.view.trails=false;
        Renderer baselineRenderer;
        auto clean=baselineRenderer.render(r).pixels;
        r.settings.view.trails=true;r.settings.view.selectedZ={-1.1,.4};
        r.snapshot.phase.time=19;r.snapshot.phase.steps=712;
        r.snapshot.phase.tracked=2;r.snapshot.phase.history=3;
        for(int mode=0;mode<2;++mode) {
            auto& p=r.snapshot.phase.particles[mode];
            p.resize(11);
            for(int k=0;k<11;++k)p[k].z={.12*k-.6,.04*k-.2};
            r.snapshot.phase.trails[mode]={{-1,-1},{0,0},{1,1},{1,-1},{0,0},{-1,1}};
        }
        auto cached=baselineRenderer.render(r).pixels;
        Renderer independentRenderer;
        auto fresh=independentRenderer.render(r).pixels;
        const bool ok=clean==cached&&clean==fresh;
        pass=pass&&ok;
        out<<"QFT_FIELD_OVERLAY_INVARIANCE VIEW="<<v<<" RESULT="<<(ok?"PASS":"FAIL")<<'\n';
    }
    return pass;
}
}
