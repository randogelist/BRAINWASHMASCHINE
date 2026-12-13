#ifndef ZG_INDEX_H
#define ZG_INDEX_H

/* Offline companion to the native explorer. Only the numbered PNGs are
   loaded by the browser. The names, revisions and settings come from the
   same catalogue and gallery entries that the renderer uses. */
#include <stdio.h>
#include <stdlib.h>
#include "model_catalogue.h"
#include "zg_gallery.h"

static void zg_index_style(FILE *f) {
    fputs("<style>\n"
          ":root{color-scheme:dark;--paper:#0e1015;--ink:#f4f3ef;--sub:#adb3c1;"
          "--line:#30343e;--accent:#b8c5ff;--mono:Consolas,'Courier New',monospace;"
          "--gap:clamp(16px,1.65vw,32px);--edge:clamp(16px,3.8vw,72px)}"
          "*{box-sizing:border-box}html{scroll-padding-top:5.5rem}"
          "body{margin:0;background:var(--paper);color:var(--ink);"
          "font:16px/1.5 'Segoe UI',system-ui,sans-serif}"
          ".wrap{max-width:1920px;margin:auto;padding-inline:var(--edge)}"
          "a{color:inherit;text-decoration:none}a:hover,summary:hover{color:var(--accent)}"
          ":focus-visible{outline:3px solid var(--accent);outline-offset:4px}"
          "header{display:flex;align-items:end;justify-content:space-between;"
          "gap:1.5rem;flex-wrap:wrap;padding:clamp(26px,4vw,64px) 0 28px}"
          ".brand,.num,.meta,nav a,code,kbd,dd{font-family:var(--mono)}"
          ".brand{font-size:.77rem;letter-spacing:.13em;color:var(--accent);font-weight:bold}"
          "h1,h2,h3,p,figure,dl,dd{margin:0}"
          "h1{font-size:clamp(2.5rem,5vw,4.5rem);line-height:1.1;letter-spacing:-.05em;"
          "font-weight:600;margin:.55rem 0 .7rem}"
          ".meta{font-size:.93rem;color:var(--sub)}"
          ".guide{max-width:34rem;color:var(--sub);font-size:.95rem}"
          ".guide p{color:var(--ink);margin-bottom:.55rem}"
          ".guide summary{color:var(--accent);font-weight:600}"
          ".guide div{margin-top:.7rem;line-height:1.9}"
          "summary{cursor:pointer}code{color:var(--ink);font-size:.92em}"
          "kbd{padding:.1em .36em;background:#1a1e27;border:1px solid #444956;"
          "border-radius:4px;color:var(--ink);font-size:.9em}"
          "nav{position:sticky;top:0;z-index:2;background:var(--paper);border-block:1px solid var(--line)}"
          "nav .wrap{display:flex;align-items:center;gap:clamp(.65rem,3vw,3rem);"
          "overflow-x:auto;white-space:nowrap;scrollbar-width:thin}"
          "nav a{font-size:.96rem;padding:1rem 0}nav a:focus-visible{outline-offset:-3px}"
          "nav a:last-child{margin-left:auto;color:var(--accent)}\n",f);
    fputs(".heading,footer{display:flex;align-items:center;gap:1.2rem}"
          ".heading{padding:2rem 0 1.15rem}.heading:after{content:'';flex:1;height:1px;background:var(--line)}"
          "h2{font-size:1.05rem;font-weight:600;letter-spacing:.01em;color:var(--sub)}"
          "section:target h2,figure:target h3{color:var(--accent)}"
          ".grid{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));"
          "gap:calc(var(--gap) + 10px) var(--gap);align-items:start}"
          ".art{display:block;background:#050609;border-radius:8px;overflow:hidden}"
          "img{display:block;width:100%;height:auto;aspect-ratio:1;object-fit:contain}"
          ".art:hover,figure:target .art{outline:2px solid var(--accent);outline-offset:2px}"
          "h3{display:flex;align-items:baseline;gap:.7rem;margin:.75rem 0 .28rem;"
          "font-size:clamp(1.05rem,1.35vw,1.34rem);font-weight:600;letter-spacing:-.018em;line-height:1.25}"
          ".num{color:var(--accent);font-size:.92em;font-weight:normal}"
          "figcaption{padding:0 2px}figcaption details{font-size:.91rem;color:var(--sub)}"
          "figcaption summary{padding:.28rem 0;width:fit-content}"
          "dl{padding:.45rem 0 .65rem}dl div{display:flex;justify-content:space-between;"
          "gap:.5rem;flex-wrap:wrap;padding:.35rem 0;border-top:1px solid var(--line)}"
          "dd{color:var(--ink);overflow-wrap:anywhere}footer{margin-top:3rem;padding:1.5rem 0 3rem;"
          "border-top:1px solid var(--line);justify-content:space-between;color:var(--sub)}"
          "@media(max-width:1379px){.grid{grid-template-columns:repeat(3,minmax(0,1fr))}}"
          "@media(max-width:959px){.grid{grid-template-columns:repeat(2,minmax(0,1fr))}}"
          "@media(max-width:639px){.grid{grid-template-columns:minmax(0,1fr)}"
          "header{gap:1rem;padding-bottom:1.15rem}nav a{font-size:.86rem}"
          ".heading{padding:1.45rem 0 .95rem}.meta{font-size:.84rem}}\n"
          "</style>\n",f);
}

/* Catalogue names use the BMP. Emit ASCII HTML even on a Windows host
   whose active console code page cannot represent the accented letters. */
static void zg_index_name(FILE *f,const wchar_t *name) {
    for (;*name;++name) {
        unsigned c=(unsigned)*name;
        if (c<32 || c>126 || c=='&' || c=='<' || c=='>' || c=='"')
            fprintf(f,"&#%u;",c);
        else fputc((int)c,f);
    }
}

static void zg_index_control(FILE *f,ZgRange range,double value) {
    /* Use the shortest %g precision that round-trips the physical value. */
    char number[64];
    for (int digits=1;digits<=17;++digits) {
        snprintf(number,sizeof number,"%.*g",digits,value);
        if (strtod(number,NULL)==value) break;
    }
    fprintf(f,"<div><dt>%s</dt><dd>%s</dd></div>",range.name,number);
}

static int zg_index_figure(FILE *f,unsigned index,unsigned depth) {
    unsigned id=zg_gallery_id(index),n=index+1;
    const ZgParameters p=zg_gallery_parameters(index);
    if (!qft_base_is_zeta_generator(id) || !zg_valid(id,p)) return 0;
    const ZgLimits z=zg_limits(id);
    const QftCandidateInfo *model=qft_candidate_info(id);
    if (!model->name || !model->revision) return 0;
    fprintf(f,"<figure id=\"candidate-%03u\"><a class=\"art\" href=\"%03u.png\">"
              "<img src=\"%03u.png\" width=\"1080\" height=\"1080\" loading=\"%s\""
              " decoding=\"async\" alt=\"Open candidate %03u, ",
            n,n,n,index<4?"eager":"lazy",n);
    zg_index_name(f,model->name);
    fprintf(f," at full resolution\"></a><figcaption><h3><a class=\"num\" href=\"#candidate-%03u\""
              " aria-label=\"Link to candidate %03u\">%03u</a>",n,n,n);
    zg_index_name(f,model->name);
    fprintf(f,"</h3><a class=\"meta\" href=\"%s#candidate-%03u\">View depth %u &rarr;</a>"
              "<details><summary>Parameters</summary><dl>",depth==16?"../index.html":"depth-16/index.html",n,depth==16?9u:16u);
    zg_index_control(f,z.phase,p.phase);
    zg_index_control(f,z.ratio,p.ratio);
    zg_index_control(f,z.shape,p.shape);
    zg_index_control(f,z.extent,p.extent);
    zg_index_control(f,(ZgRange){"Exposure",.25,2.,1.},zg_gallery_exposure(index));
    fprintf(f,"<div><dt>Operator</dt><dd>%s</dd></div></dl></details></figcaption></figure>\n",
            model->revision);
    return !ferror(f);
}

static int zg_write_index(const char *path,unsigned depth) {
    if (!path || !*path) return 0;
    FILE *f=fopen(path,"wb");
    if (!f) return 0;
    const unsigned group=20,total=ZG_GALLERY_COUNT;
    fputs("<!doctype html>\n<html lang=\"en\"><head><meta charset=\"utf-8\">"
          "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
          "<title>Zeta fractals &middot; BRAINWASHMASCHINE</title>\n",f);
    zg_index_style(f);
    fprintf(f,"</head><body id=\"top\"><div class=\"wrap\"><header>"
              "<div><div class=\"brand\">BRAINWASHMASCHINE</div><h1>Zeta fractals</h1>"
              "<p class=\"meta\">%u candidates &middot; Depth %u &middot; 1080 &times; 1080</p></div>"
              "<div class=\"guide\"><p>Open any image at full size. The stills show the slider centres with motion off.</p>"
              "<details><summary>Live explorer controls</summary><div>"
              "Open <code>run_gallery.cmd</code> for the live explorer "
              "(<code>--zeta-gallery</code>). These keys work in the explorer.<br>"
              "<kbd>D</kbd> Depth 9 / 16 &nbsp; <kbd>Space</kbd> Pause motion<br>"
              "Arrows show the slider centre and current value. Set loop radius to zero for a static image.<br>"
              "<kbd>G</kbd> Jump to a number &nbsp; <kbd>Page Up</kbd> Previous &nbsp; "
              "<kbd>Page Down</kbd> Next<br><kbd>M</kbd> Save a mark &nbsp; <kbd>R</kbd> Reset"
              "</div></details></div></header></div>\n"
              "<nav aria-label=\"Candidate ranges\"><div class=\"wrap\">",total,depth);
    fprintf(f,"<a href=\"%s\">Depth %u &rarr;</a>",depth==16?"../index.html":"depth-16/index.html",depth==16?9u:16u);
    for (unsigned start=0;start<total;start+=group) {
        unsigned end=start+group<total?start+group:total;
        fprintf(f,"<a href=\"#run-%03u\">%03u&ndash;%03u</a>",start+1,start+1,end);
    }
    fputs("<a href=\"#top\">Top &uarr;</a></div></nav>\n<main class=\"wrap\">\n",f);
    for (unsigned start=0;start<total;start+=group) {
        unsigned end=start+group<total?start+group:total;
        fprintf(f,"<section id=\"run-%03u\"><div class=\"heading\"><h2>Candidates %03u&ndash;%03u"
                  "</h2></div><div class=\"grid\">\n",start+1,start+1,end);
        for (unsigned i=start;i<end;++i) {
            if (!zg_index_figure(f,i,depth)) { fclose(f); return 0; }
        }
        fputs("</div></section>\n",f);
    }
    fputs("<footer><span>Zeta fractals</span><a href=\"#top\">Back to top &uarr;</a></footer>"
          "</main></body></html>\n",f);
    int ok=!ferror(f);
    return fclose(f)==0 && ok;
}
#endif
