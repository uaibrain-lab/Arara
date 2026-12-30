// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <string>
#include <string_view>
namespace Jadyx::PortalWeb {
// The page is laid out like the console frontend: the wordmark and segmented tabs in the header,
// one tab for each kind of thing the player manages. What exists comes first and adding to it
// second, and upload controls appear only while there is an upload. Games open into their
// updates/DLC/save. Palette, Inter and capsule buttons follow
// Jadyx::Palette; the only colour is the logo's. The CSP allows images from the portal itself
// (/logo.png) and nothing external, so icons are inline SVG.
inline constexpr std::string_view Page=R"HTML(<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#08090b"><link rel="icon" href="/logo.png"><title>Arara Portal</title><style>
:root{color-scheme:dark;--canvas:#08090b;--surface:#111315;--row:#16181b;--graphite:#1c1f23;--active:#26282b;--text:#f5f5f7;--muted:#92959a;--hint:#b4b7bb;
 --warn:#f0c27a;--cyan:#2eb5e5;--crimson:#e02b41;--line:rgba(255,255,255,.08);--field:#2a2d31;
 font-family:Inter,"Segoe UI Variable Text","Segoe UI",system-ui,-apple-system,Roboto,sans-serif;font-size:15px;line-height:22px;-webkit-font-smoothing:antialiased}
*{box-sizing:border-box}button,input{font-family:inherit}[hidden]{display:none!important}
body{margin:0;min-height:100vh;display:flex;flex-direction:column;color:var(--text);background:var(--canvas);
 background-image:radial-gradient(1100px 520px at 50% -18%,rgba(255,255,255,.07),transparent 70%);background-repeat:no-repeat}
h1,h2,h3,p{margin:0}h1{font-size:34px;line-height:42px;font-weight:600;letter-spacing:-.02em}
h2{font-size:24px;line-height:30px;font-weight:600;letter-spacing:-.01em}h3{font-size:16px;line-height:22px;font-weight:600}
p,small{color:var(--muted)}svg{flex:none}
.ico{width:22px;height:22px;stroke:currentColor;fill:none;stroke-width:1.75;stroke-linecap:round;stroke-linejoin:round}
.bar{position:sticky;top:0;z-index:10;display:grid;grid-template-columns:1fr auto 1fr;align-items:center;gap:16px;min-height:76px;padding:0 40px;
 background:rgba(8,9,11,.8);backdrop-filter:blur(16px);-webkit-backdrop-filter:blur(16px);border-bottom:1px solid var(--line)}
.brand{display:flex;align-items:center;gap:12px;min-width:0}.brand img{width:44px;height:44px}
.word{font-size:19px;font-weight:600;letter-spacing:.42em;white-space:nowrap}
.caps{font-size:11px;font-weight:600;letter-spacing:.16em;text-transform:uppercase;color:var(--muted);padding-left:12px;border-left:1px solid rgba(255,255,255,.18)}
.tabs{display:none;padding:4px;border-radius:999px;background:rgba(28,31,35,.78);border:1px solid rgba(255,255,255,.12)}body:has(#pair[hidden]) .tabs{display:flex}
.tabs button{height:36px;padding:0 24px;border:0;background:none;color:var(--muted)}.tabs button:hover:not(:disabled){background:none;color:var(--text)}
.tabs button[aria-selected=true],.tabs button[aria-selected=true]:hover{background:var(--text);color:var(--canvas)}
.link{justify-self:end;display:inline-flex;align-items:center;gap:8px;height:34px;padding:0 14px;border-radius:999px;background:rgba(255,255,255,.05);border:1px solid var(--line);
 font-size:13px;font-weight:600;color:var(--hint);white-space:nowrap}
.link i{width:8px;height:8px;border-radius:50%;background:var(--muted)}.status-on{display:none}
body:has(#pair[hidden]) .link i{background:var(--cyan);box-shadow:0 0 0 3px rgba(46,181,229,.22)}
body:has(#pair[hidden]) .status-off{display:none}body:has(#pair[hidden]) .status-on{display:inline}
.shell{flex:1;width:100%;max-width:1200px;margin:0 auto;padding:36px 40px 48px}
.kicker{font-size:12px;line-height:16px;font-weight:600;letter-spacing:.16em;text-transform:uppercase;color:var(--muted)}
#message{position:sticky;top:92px;z-index:5;margin-bottom:24px;padding:14px 16px;border-radius:14px;color:var(--warn);background:rgba(28,24,16,.94);
 border:1px solid rgba(240,194,122,.3);white-space:pre-wrap;overflow-wrap:anywhere}#message:empty{display:none}
.gate{max-width:500px;margin:4vh auto 0;text-align:center}
.gate img{width:132px;height:132px;filter:drop-shadow(0 18px 40px rgba(0,0,0,.6))}.gate .kicker{margin-top:20px}.gate h1{margin-top:10px}
#intro{font-size:17px;line-height:25px;margin:12px auto 0;max-width:26em}
#pair{margin-top:32px;padding:28px;border-radius:20px;background:var(--surface);border:1px solid var(--line);box-shadow:0 32px 64px -32px rgba(0,0,0,.7)}
#pair label{display:block;font-size:14px;font-weight:500;color:var(--hint);margin-bottom:12px}
#code{width:100%;height:76px;text-align:center;font-size:34px;font-weight:600;line-height:1;font-variant-numeric:tabular-nums;letter-spacing:.38em;text-indent:.38em;
 background:var(--canvas);color:var(--text);border:1px solid var(--field);border-radius:16px;transition:border-color .15s}
#code::placeholder{color:#3a3d42}#code:focus{border-color:var(--text);outline:none;box-shadow:0 0 0 6px rgba(255,255,255,.08)}
#connect{width:100%;height:52px;margin-top:14px}.hint{font-size:13px;margin-top:12px}
#connection{margin-top:16px;font-size:14px;color:var(--hint)}#connection:empty{display:none}
.app{display:none}body:has(#pair[hidden]) .app{display:block}body:has(#pair[hidden]) .gate{display:none}
.view{max-width:960px;margin:0 auto}#view-system>.card+.card,#view-system>.card+nav.seg,#view-system>nav+.card{margin-top:24px}
.head-row{display:flex;align-items:flex-start;justify-content:space-between;gap:20px;margin-bottom:24px}.head-row .head{margin:0}.head-row button{flex:none}.head-actions{display:flex;flex-wrap:wrap;gap:10px;justify-content:flex-end}#ps2-import .ps2-status{margin:0 0 20px}#ps2-import select{display:block;width:100%;min-height:48px;margin-bottom:16px;padding:0 16px;font:inherit;color:var(--text);background:var(--canvas);border:1px solid var(--field);border-radius:12px}#ps2-import select:focus-visible{outline:2px solid var(--text);outline-offset:3px}#ps2-import-note{margin-top:12px;color:var(--cyan)}#ps2-import-note:empty{display:none}#ps2-import .drop{padding:24px 16px}#ps2-import #ps2-bios-status,#ps2-import #ps2-cards-status{margin-top:6px}
.items:empty{display:none}#amiibo-results{margin:16px 0 0}#amiibo-items{margin:0}
.amiibo-tools{display:flex;gap:10px;margin-bottom:12px}.amiibo-tools button{flex:none;height:48px}
#amiibo-search{flex:1;min-width:0;height:48px;padding:0 16px;font:inherit;background:var(--canvas);color:var(--text);border:1px solid var(--field);border-radius:12px}#amiibo-search:focus{outline:none;border-color:var(--text)}
#amiibo-count{font-size:13px;margin:0 0 12px;font-variant-numeric:tabular-nums}#amiibo-count:empty{display:none}#amiibo-key-status{margin-bottom:20px;color:var(--text)}
.actions:not(:has(>:not([hidden]))){display:none}
#amiibo-note{position:sticky;top:92px;z-index:5;margin-bottom:16px;padding:12px 14px;border-radius:12px;color:var(--cyan);background:var(--row);border:1px solid var(--line)}#amiibo-note:empty{display:none}
.tag{font-size:10px;line-height:20px;font-style:normal;font-weight:600;letter-spacing:.08em;text-transform:uppercase;padding:0 8px;border-radius:999px;border:1px solid var(--line);color:var(--muted);white-space:nowrap}
.store{display:flex;align-items:center;gap:14px;margin-top:16px;padding:14px 16px;border-radius:16px;background:var(--surface);border:1px solid var(--line);color:var(--hint)}
#space{font-size:14px;font-weight:600;color:var(--text);font-variant-numeric:tabular-nums;white-space:pre-line}#space:empty::before{content:"—"}
.card{background:var(--surface);border:1px solid var(--line);border-radius:20px;padding:32px;box-shadow:0 32px 64px -32px rgba(0,0,0,.7)}
.head{margin-bottom:24px}.head p{margin-top:6px;max-width:44em}
.drop{position:relative;display:flex;flex-direction:column;align-items:center;gap:6px;padding:40px 20px;border:1.5px dashed rgba(255,255,255,.16);border-radius:16px;
 background:rgba(255,255,255,.02);text-align:center;cursor:pointer;transition:border-color .15s,background .15s}
.drop .ico{width:30px;height:30px;color:var(--hint);margin-bottom:4px}.drop strong{font-weight:600;color:var(--text)}.drop span{font-size:13px;color:var(--muted)}
.drop .picked{margin-top:6px;color:var(--cyan);font-weight:600;overflow-wrap:anywhere}.drop .picked:empty{display:none}
.drop input,.folder input{position:absolute;inset:0;width:100%;height:100%;opacity:0;cursor:pointer}
.drop:hover,.drop.over{border-color:rgba(255,255,255,.5);background:rgba(255,255,255,.05)}
.drop:focus-within,.folder:focus-within{outline:2px solid var(--text);outline-offset:3px}
.drop:has(input:disabled){opacity:.45;cursor:default}.drop:has(input:disabled) input{cursor:default}
.queue-list li.q-sending b{color:var(--text)}.queue-list li.q-done small{color:var(--hint)}.queue-list li.q-failed small{color:var(--warn,#f0c27a)}.queue-list li.q-waiting{opacity:.7}.cover-choices{display:grid;grid-template-columns:repeat(auto-fill,minmax(120px,1fr));gap:12px;margin-top:12px}.cover-choice{display:flex;flex-direction:column;gap:6px;padding:8px;border-radius:12px;background:var(--surface);border:1px solid var(--line);text-align:left;cursor:pointer}.cover-choice .art{aspect-ratio:3/4;border-radius:8px;background:var(--graphite) center/cover no-repeat}.cover-choice small{font-size:12px;color:var(--hint);overflow:hidden;text-overflow:ellipsis;white-space:nowrap}label.field{display:block;margin-top:16px}label.check{display:flex;gap:10px;align-items:flex-start;margin:16px 0;font-size:14px;color:var(--hint);line-height:1.4}label.check input{margin-top:2px;flex:none}label.field>span{display:block;font-size:14px;font-weight:500;color:var(--hint);margin-bottom:8px}label.field>input{width:100%}#game-edit summary{cursor:pointer;font-weight:600}.field{margin-top:20px}.field label{display:block;font-size:14px;font-weight:500;color:var(--hint);margin-bottom:8px}
input#name,#ra-user,#ra-pass{width:100%;height:48px;padding:0 16px;font:inherit;background:var(--canvas);color:var(--text);border:1px solid var(--field);border-radius:12px;box-sizing:border-box}
input#name:focus,#ra-user:focus,#ra-pass:focus{outline:none;border-color:var(--text)}input#name:disabled,#ra-user:disabled,#ra-pass:disabled{opacity:.5}
button{font-size:14px;font-weight:600;line-height:1;height:44px;padding:0 22px;border-radius:999px;border:1px solid var(--line);cursor:pointer;color:var(--text);background:var(--graphite);
 transition:background .15s,color .15s,transform .15s,box-shadow .15s,opacity .15s}
button:hover:not(:disabled){background:var(--active)}
button.primary{background:var(--text);color:var(--canvas);border-color:transparent}
button.primary:hover:not(:disabled){background:#fff;transform:translateY(-1px);box-shadow:0 10px 26px -10px rgba(255,255,255,.35)}
button.danger{color:#f59aa5}button:disabled{opacity:.4;cursor:default}
button:focus-visible,input:focus-visible{outline:2px solid var(--text);outline-offset:3px}
.actions{display:flex;gap:10px;flex-wrap:wrap;margin-top:24px}
.panel{margin-top:24px;padding:20px;border-radius:16px;background:var(--row);border:1px solid var(--line)}
.panel-top{display:flex;align-items:baseline;justify-content:space-between;gap:16px;margin-bottom:12px}
#job,#system-job{color:var(--text);font-weight:500;white-space:pre-wrap;overflow-wrap:anywhere}
.pct{font-size:22px;font-weight:600;font-variant-numeric:tabular-nums;white-space:nowrap}
progress{display:block;width:100%;height:8px;border:0;border-radius:999px;overflow:hidden;background:var(--graphite);-webkit-appearance:none;appearance:none}
progress::-webkit-progress-bar{background:var(--graphite);border-radius:999px}
progress::-webkit-progress-value{background:linear-gradient(90deg,var(--cyan),var(--crimson));border-radius:999px;transition:width .3s}
progress::-moz-progress-bar{background:linear-gradient(90deg,var(--cyan),var(--crimson));border-radius:999px}
.stats{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:10px;margin-top:16px;font-variant-numeric:tabular-nums}
.stats p{font-size:13px;color:var(--hint);padding:10px 12px;border-radius:10px;background:rgba(255,255,255,.03)}.stats p:empty{display:none}
.sub{display:flex;flex-direction:column;gap:16px}.sub p{margin-top:-10px}
.folder{position:relative;display:inline-flex;align-items:center;gap:8px;align-self:flex-start;font-size:13px;font-weight:600;color:var(--hint);
 padding:8px 14px;border-radius:999px;border:1px solid var(--line);cursor:pointer}.folder:hover{color:var(--text);border-color:rgba(255,255,255,.3)}.folder .ico{width:16px;height:16px}
.sub .primary{align-self:flex-start}
.review{margin-top:16px;padding:20px;border-radius:16px;background:var(--canvas);border:1px solid var(--line)}
#system-versions{white-space:pre-line;color:var(--text);font-variant-numeric:tabular-nums;line-height:26px}
#system-warnings{white-space:pre-line;margin-top:14px;padding:12px 14px;border-radius:12px;color:var(--warn);background:rgba(240,194,122,.08);border:1px solid rgba(240,194,122,.24)}
#system-warnings:empty{display:none}
#system-warning-row{display:flex;align-items:center;gap:10px;margin-top:14px;color:var(--text);cursor:pointer}
input[type=checkbox]{width:18px;height:18px;margin:0;accent-color:var(--text)}
#system-confirm,#system-cancel{margin-top:16px}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:20px 18px}
div.tile{position:relative;cursor:pointer;outline:none}div.tile:focus-visible .art,.tile-main:focus-visible .art{outline:2px solid var(--text);outline-offset:3px}.tile-main{display:flex;flex-direction:column;align-items:stretch;gap:6px;outline:none;cursor:pointer}
.tile-tools{position:absolute;top:8px;right:8px;display:flex;gap:6px;opacity:0;transition:opacity .15s}
.tile:hover .tile-tools,.tile:focus-within .tile-tools{opacity:1}@media (hover:none){.tile-tools{opacity:1}}@media (pointer:coarse){.tile-tools{gap:8px}.tile-tools button{width:44px;height:44px}}.formats{margin:12px 0 4px;color:var(--muted)}.formats summary{cursor:pointer;min-height:44px;display:flex;align-items:center}.formats ul{margin:4px 0 0;padding-left:18px;line-height:1.6}.formats b{color:var(--text);font-weight:600}
.tile-tools button{display:grid;place-items:center;width:34px;height:34px;padding:0;border-radius:10px;background:rgba(8,9,11,.82);border:1px solid rgba(255,255,255,.14);backdrop-filter:blur(8px)}
.tile-tools svg{width:17px;height:17px;fill:none;stroke:currentColor;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round}
.tile-tools .delete{color:#ff6b7d}.tile-tools .delete:hover:not(:disabled){background:rgba(224,43,65,.25);border-color:rgba(224,43,65,.6)}
.tile.add .art{border:1.5px dashed rgba(255,255,255,.22);background:rgba(255,255,255,.02);color:var(--hint)}
.tile.add .art svg{width:44px;height:44px;fill:none;stroke:currentColor;stroke-width:1.6;stroke-linecap:round}
.tile.add:hover .art{border-color:var(--cyan);color:var(--cyan)}
.confirm-back{position:fixed;inset:0;z-index:40;display:grid;place-items:center;padding:20px;background:rgba(0,0,0,.6);backdrop-filter:blur(6px)}
.confirm-back[hidden]{display:none}.confirm{max-width:520px;width:100%}.confirm h3{font-size:20px;line-height:28px}.confirm p{margin-top:10px}
.chips{display:flex;flex-wrap:wrap;gap:10px;margin-top:4px}.chips button{height:auto;min-height:64px;min-width:120px;padding:10px 16px;border-radius:14px;flex-direction:column;align-items:flex-start;gap:2px;text-align:left}
.chips button small{font-size:12px;color:var(--muted);font-weight:400}.chips button[aria-pressed="true"]{border-color:var(--cyan);background:rgba(46,181,229,.12);color:var(--text)}
#iso-platform-field select{position:absolute;width:1px;height:1px;opacity:0;pointer-events:none}
.checklist{list-style:none;margin:0;padding:0;display:grid;gap:10px}
.check-row{display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:12px;padding:14px 16px;border:1px solid var(--line);border-radius:14px;background:var(--row)}
.check-name{display:flex;flex-direction:column;gap:2px}.check-name small{color:var(--muted);font-size:12px;line-height:18px}
.check-items{display:flex;flex-wrap:wrap;align-items:center;gap:8px}.check-items button{height:34px;padding:0 14px;font-size:13px}
#system-check{margin-bottom:20px}.tour{margin-bottom:24px}.tour ul{margin:12px 0 0;padding-left:20px;display:grid;gap:6px}.tour li b{color:var(--text)}
button.tile{display:flex;flex-direction:column;align-items:stretch;gap:6px;height:auto;padding:0;border:0;border-radius:16px;background:none;text-align:left;font-weight:400}
button.tile:hover:not(:disabled){background:none}.tile:hover .art{transform:translateY(-2px);border-color:rgba(255,255,255,.32);box-shadow:0 18px 36px -18px rgba(0,0,0,.9)}
.art{display:grid;place-items:center;aspect-ratio:1;width:100%;margin-bottom:4px;border-radius:14px;border:1px solid var(--line);background:var(--row) center/cover no-repeat;
 font-size:34px;font-weight:600;color:var(--muted);transition:transform .15s,border-color .15s,box-shadow .15s}
.tile b{font-size:14px;line-height:19px;font-weight:600;overflow:hidden;display:-webkit-box;-webkit-line-clamp:2;-webkit-box-orient:vertical}.tile small{font-size:12px;line-height:16px}
#library-empty,#library-filtered{padding:40px 0;text-align:center}
.library-tools{display:flex;flex-wrap:wrap;align-items:center;gap:12px;margin:0 0 22px}.library-tools .search{position:relative;flex:1 1 240px;display:flex;align-items:center;min-width:0}
.library-tools .search .ico{position:absolute;left:15px;width:18px;height:18px;color:var(--muted);pointer-events:none}
#library-search{width:100%;height:44px;padding:0 16px 0 44px;font:inherit;background:var(--canvas);color:var(--text);border:1px solid var(--field);border-radius:999px;transition:border-color .15s}
#library-search:focus{outline:none;border-color:var(--text);box-shadow:0 0 0 5px rgba(255,255,255,.06)}#library-search::placeholder{color:var(--muted)}
.library-tools .seg.minor{margin:0}.library-tools .seg.minor button{height:44px}.library-tools .seg.minor button small{margin-left:6px;font-size:12px;color:inherit;opacity:.65;font-variant-numeric:tabular-nums}#library-note{margin:-8px 0 20px;color:var(--cyan);font-weight:500}#library-note:empty{display:none}
button.back{height:34px;padding:0 14px;margin-bottom:20px;font-size:13px;color:var(--hint)}
.hero{display:grid;grid-template-columns:96px minmax(0,1fr) auto;gap:20px;align-items:center;margin-bottom:8px}.hero .art{width:96px;margin:0}
.hero{margin-bottom:24px}.hero p{margin-top:4px}
.sr{position:absolute;width:1px;height:1px;overflow:hidden;clip-path:inset(50%)}
.seg{max-width:100%;overflow-x:auto;scrollbar-width:none}@media (max-width:600px){.seg{-webkit-mask-image:linear-gradient(90deg,#000 calc(100% - 32px),transparent);mask-image:linear-gradient(90deg,#000 calc(100% - 32px),transparent)}.seg::after{content:"";flex:0 0 28px}}.seg::-webkit-scrollbar{display:none}.seg button{flex:none;white-space:nowrap}
.seg.minor{display:flex;width:max-content;padding:0;gap:6px;background:none;border:0;border-radius:0}.seg.minor button{padding:0 16px;border:1px solid var(--line)}
.seg.minor button[aria-selected=true],.seg.minor button[aria-selected=true]:hover{background:var(--active);color:var(--text);border-color:rgba(255,255,255,.28)}
.card>.seg.minor{margin-bottom:24px}
.titled{display:flex;align-items:center;flex-wrap:wrap;gap:8px 14px}.state{display:inline-flex;align-items:center;gap:7px;height:26px;padding:0 11px;border-radius:999px;font-size:12px;font-weight:600;color:var(--hint);background:rgba(255,255,255,.05);border:1px solid var(--line)}
.state::before{content:"";width:7px;height:7px;border-radius:50%;background:var(--muted)}.state.ok{color:#8fe0b0;border-color:rgba(98,208,145,.3);background:rgba(98,208,145,.08)}.state.ok::before{background:#62d091}.state.missing{color:var(--warn);border-color:rgba(240,194,122,.3);background:rgba(240,194,122,.08)}.state.missing::before{background:var(--warn)}
.link{grid-column:-2/-1;justify-self:end}.drop+.folder,.drop+label,.drop+.row{margin-top:12px}
.stack{display:flex;flex-direction:column;gap:16px}.stack>.head{margin:0 0 8px}.stack .card .head{margin-bottom:18px}.stack[hidden]{display:none}
.avatar-editor{display:flex;flex-wrap:wrap;align-items:center;gap:28px;margin-top:20px}.avatar-editor canvas{width:160px;height:160px;border-radius:50%;background:var(--graphite)}
.sliders{flex:1;min-width:200px;display:grid;gap:6px}.sliders label{font-size:13px;font-weight:500;color:var(--hint)}input[type=range]{width:100%;height:24px;margin:0 0 8px;accent-color:var(--text);cursor:pointer}
.drop.small{margin-top:16px;padding:22px 16px}#profile-note:not(:empty),#avatar-note:not(:empty){margin-top:14px;color:var(--cyan)}#profile-progress{margin-top:16px}
.remove-zone{display:flex;align-items:center;justify-content:space-between;gap:20px;margin-top:32px;padding-top:24px;border-top:1px solid var(--line)}.remove-zone p{font-size:13px;max-width:52em}.remove-zone button{flex:none}
#save-batch{margin-top:28px}#save-batch summary{cursor:pointer;font-weight:600;color:var(--hint)}#save-batch[open] summary{margin-bottom:14px;color:var(--text)}
.seg{display:inline-flex;padding:4px;margin-bottom:16px;border-radius:999px;background:var(--row);border:1px solid var(--line)}
.seg button{height:34px;border:0;background:none;color:var(--muted)}.seg button:hover:not(:disabled){background:none;color:var(--text)}
.seg button[aria-selected=true],.seg button[aria-selected=true]:hover{background:var(--text);color:var(--canvas)}
#dump-box{display:flex;flex-direction:column;gap:12px}#dump-box>*{margin:0}#dump-box .folder{align-self:flex-start}#dump-box p:empty{display:none}#ps2-game-note{margin-top:10px}
.items{display:flex;flex-direction:column;gap:8px;margin:0 0 20px;padding:0;list-style:none}
.items li{display:flex;align-items:center;gap:14px;padding:12px 14px;border-radius:14px;background:var(--row);border:1px solid var(--line)}
.items li span{flex:1;min-width:0}.items b{display:block;font-weight:600;overflow-wrap:anywhere}.items small{display:block;font-size:13px}
.items li.empty{justify-content:center;color:var(--muted)}.items button{height:36px;padding:0 16px}
.items .meta{display:flex;align-items:center;flex-wrap:wrap;gap:6px 10px;margin-top:4px}.items .meta small{display:inline}
.loc{display:inline-flex;align-items:center;gap:5px;height:22px;padding:0 9px;border-radius:999px;font-size:11px;font-weight:600;letter-spacing:.02em;white-space:nowrap;
 color:var(--hint);background:rgba(255,255,255,.05);border:1px solid var(--line)}.loc .ico{width:13px;height:13px;stroke-width:2}
.loc.dev{color:var(--cyan);background:rgba(46,181,229,.1);border-color:rgba(46,181,229,.3)}.loc.ext{color:var(--muted);background:none}
.row-actions{display:flex;align-items:center;gap:8px;flex:none}
button.move{display:inline-flex;align-items:center;gap:7px;color:var(--hint)}button.move .ico{width:15px;height:15px;stroke-width:2}
button.move.dev:hover:not(:disabled){color:var(--cyan);border-color:rgba(46,181,229,.4)}
.moving{display:flex;flex-direction:column;align-items:flex-end;gap:6px;width:180px;flex:none}.moving em{font-style:normal;font-size:12px;font-weight:600;color:var(--cyan);font-variant-numeric:tabular-nums;white-space:nowrap}
.moving progress{height:6px}.items li.busy-row{border-color:rgba(46,181,229,.35)}
#content-where{margin:0 0 8px}#content-where button{display:inline-flex;align-items:center;gap:7px}#content-where .ico{width:15px;height:15px;stroke-width:2}
#content-where-hint{font-size:13px;margin:0 0 16px;font-variant-numeric:tabular-nums}#content-where-hint b{color:var(--text);font-weight:600}#content-where-hint.dev b{color:var(--cyan)}
#save-intro,#save-warning{font-size:13px;margin:0 0 16px}#save-pane .drop{margin-top:20px}#save-warning{margin-top:12px}#logs-help{margin-top:6px;max-width:44em}
#save-error{margin:0 0 16px;padding:12px 14px;border-radius:12px;color:var(--warn);background:rgba(240,194,122,.08);border:1px solid rgba(240,194,122,.24);overflow-wrap:anywhere}
button.link{height:auto;padding:0;border:0;background:none;color:var(--cyan);text-decoration:underline;font-weight:500}button.link:hover:not(:disabled){background:none}
#save-help{margin:0 0 20px;padding:14px 16px;border-radius:12px;background:var(--row);border:1px solid var(--line)}#save-help.flash{border-color:var(--cyan)}
#save-help pre{margin:0 0 10px;font:13px/1.5 ui-monospace,Consolas,monospace;overflow-x:auto;color:var(--text)}#save-help p{font-size:13px;margin-top:6px}
footer{display:flex;align-items:center;justify-content:center;gap:8px;padding:24px 16px 32px;font-size:13px;color:var(--muted)}footer .ico{width:16px;height:16px}
body.updating .tabs{visibility:hidden}body.updating #view-content,body.updating #view-amiibo,body.updating #view-system,body.updating #view-profiles{display:none!important}
#view-update{display:none;max-width:760px;margin:0 auto}body.updating #view-update{display:block}
.update-top{display:flex;align-items:flex-start;justify-content:space-between;gap:16px;margin-bottom:32px}.update-top h1{margin-top:8px}.update-top p{margin-top:6px}
.badge{display:inline-flex;align-items:center;gap:6px;height:30px;padding:0 12px;border-radius:999px;font-size:12px;font-weight:600;white-space:nowrap;
 color:var(--cyan);background:rgba(46,181,229,.1);border:1px solid rgba(46,181,229,.3)}.badge .ico{width:15px;height:15px;stroke-width:2.25}
.steps{display:flex;flex-direction:column;margin:0;padding:0;list-style:none}#guide{margin-bottom:24px}#guide.collapsed{padding-top:16px;padding-bottom:16px}#guide.collapsed .guide-steps{display:none}#guide.collapsed .head-row{margin-bottom:0}.guide-steps li:last-child{padding-bottom:0}.guide-steps .actions{margin-top:10px}.guide-steps li.done p{display:none}.guide-steps li.done{padding-bottom:18px}#guide-open{align-self:flex-start}
.steps li{position:relative;display:grid;grid-template-columns:36px minmax(0,1fr);gap:18px;padding-bottom:28px}
.steps li:not(:last-child)::after{content:"";position:absolute;left:17px;top:46px;bottom:8px;width:2px;border-radius:1px;background:var(--graphite)}
.steps li.done::after{background:var(--text)}
.steps .n{display:grid;place-items:center;width:36px;height:36px;border-radius:50%;font-weight:600;background:var(--graphite);color:var(--muted);transition:background .2s,box-shadow .2s}
.steps li.done .n,.steps li.now .n{background:var(--text);color:var(--canvas)}.steps li.now .n{box-shadow:0 0 0 6px rgba(255,255,255,.1)}
.steps h3{margin-top:7px}.steps li:not(.done):not(.now) h3{color:var(--muted)}.steps p{margin-top:4px;max-width:36em}.steps .actions{margin-top:16px}
a.pill{display:inline-flex;align-items:center;gap:8px;height:44px;padding:0 20px;border-radius:999px;border:1px solid var(--line);font-size:14px;font-weight:600;
 color:var(--hint);text-decoration:none}a.pill:hover{color:var(--text);border-color:rgba(255,255,255,.3)}a.pill .ico{width:16px;height:16px}
a.pill#nx-open{color:var(--canvas);background:var(--text);border-color:transparent}
#nx-note{margin-top:4px}#nx-note:empty{display:none}#nx-url{width:100%}
.keep{padding:14px 16px;border-radius:14px;color:var(--warn);background:rgba(240,194,122,.08);border:1px solid rgba(240,194,122,.24)}
#update-skip{margin:24px 0 0;align-self:center}.update-foot{display:flex;justify-content:center}
.installing{padding:24px 0 8px;text-align:center}.installing p{max-width:30em;margin:10px auto 0}.installing button{margin-top:24px}
.spin{width:48px;height:48px;margin:0 auto 22px;border-radius:50%;border:3px solid var(--graphite);border-top-color:var(--cyan);animation:spin 1s linear infinite}
@keyframes spin{to{transform:rotate(360deg)}}
#update-banner{max-width:960px;margin:0 auto 24px}#update-banner .panel-top{align-items:center;margin:0}#update-banner p{margin-top:4px}
@media(max-width:860px){.bar{grid-template-columns:minmax(0,1fr) auto;padding:12px 16px;row-gap:12px}.link{grid-area:1/2}.tabs{grid-area:2/1/auto/-1}.tabs button{flex:1;padding:0 8px}.seg button{padding:0 16px}.card>.seg.minor{width:auto;gap:4px}.card>.seg.minor button{flex:1 0 auto;padding:0 10px}.remove-zone{flex-direction:column;align-items:stretch}
 .shell{padding:20px 16px 32px}
 #message,#amiibo-note{top:132px}.head-row{flex-direction:column}.head-actions{width:100%;justify-content:flex-start}
 .items li:has(.row-actions),.items li:has(.moving){flex-wrap:wrap}.row-actions{width:100%}.row-actions button{flex:1}.moving{width:100%;align-items:stretch}
 .grid{grid-template-columns:repeat(auto-fill,minmax(120px,1fr))}.hero{grid-template-columns:72px minmax(0,1fr)}.hero .art{width:72px}
 .card{padding:22px}h1{font-size:28px;line-height:34px}.actions button{flex:1 1 calc(50% - 10px);height:auto;min-height:44px;padding:10px 16px;line-height:1.25}#code{font-size:28px;letter-spacing:.28em;text-indent:.28em}}
@media(max-width:600px){.update-top{flex-direction:column}.steps li{gap:14px}.steps .actions>*{flex:1 1 100%;justify-content:center}}
@media(max-width:420px){.brand img{width:36px;height:36px}.word{font-size:16px;letter-spacing:.3em}.caps,.link span{display:none}.link{padding:0 11px}}
@media(prefers-reduced-motion:reduce){*{transition:none!important}}
.ps2-card-manager{margin-top:20px}
.ps2-card-manager .items{margin:0}
.ps2-card-manager .items>li{flex-wrap:wrap}
.ps2-card-manager .ps2-save-detail{flex:1 0 100%;min-width:0;border-top:1px solid var(--line);padding-top:16px;margin-top:2px}
.ps2-card-manager .ps2-save-detail .items{margin:12px 0 16px}
.ps2-card-manager .ps2-save-detail .items li{background:var(--surface)}
.ps2-card-manager .ps2-save-detail .ps2-save-grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(min(100%,180px),1fr));gap:10px}
.ps2-card-manager .ps2-save-grid>li{min-width:0;display:flex;flex-direction:column;align-items:stretch;gap:10px;padding:12px;border:1px solid var(--line);border-radius:12px}
.ps2-save-grid .ps2-save-label{display:flex;flex-direction:column;align-items:center;text-align:center;gap:6px;min-width:0;overflow-wrap:anywhere}
.ps2-save-preview{display:grid;place-items:center;width:96px;height:96px;border-radius:12px;background:var(--canvas);color:var(--muted);font-weight:700;flex:none}
.ps2-save-preview canvas{width:96px;height:96px}
.ps2-save-grid .ps2-icon-play{font-size:12px;min-height:32px;padding:4px 8px}
.ps2-save-grid .row-actions{width:100%;flex-wrap:wrap;justify-content:center}
.ps2-save-grid .row-actions button{flex:1;min-width:0}
.ps2-card-manager .ps2-save-detail .drop{padding:24px 16px}
.ps2-card-capacity{display:block;width:100%;height:6px;margin:10px 0 16px;border:0;border-radius:999px;overflow:hidden;background:var(--graphite);accent-color:var(--cyan)}
.ps2-card-capacity::-webkit-progress-bar{background:var(--graphite)}.ps2-card-capacity::-webkit-progress-value{background:var(--cyan);border-radius:999px}.ps2-card-capacity::-moz-progress-bar{background:var(--cyan)}
.ps2-card-manager .ps2-save-detail .actions{margin-top:12px}
.ps2-save-review{white-space:pre-wrap;overflow-wrap:anywhere;border:1px solid var(--line);border-radius:12px;padding:12px;margin-top:12px}
.ps2-card-manager .ps2-save-detail .actions button{height:44px}
#ps2-card-note:not(:empty){margin-top:12px;overflow-wrap:anywhere}
@media(max-width:600px){.ps2-card-manager>.items>li>span{flex-basis:100%}.ps2-card-manager .row-actions{width:100%;flex-wrap:wrap}.ps2-card-manager .row-actions button{flex:1}}
</style>
<body><header class="bar"><div class="brand"><img src="/logo.png" alt="Arara" width="44" height="44"><span class="word">ARARA</span><span class="caps">Portal</span></div>
<nav class="tabs" role="tablist"><button id="tab-games" role="tab" aria-selected="true">Games</button><button id="tab-nextendo" role="tab" aria-selected="false" hidden>Nextendo</button><button id="tab-profiles" role="tab" aria-selected="false" hidden>Profiles</button><button id="tab-system" role="tab" aria-selected="false">System</button></nav>
<span class="link" role="status"><i></i><span class="status-off" id="status-off">Not connected</span><span class="status-on" id="status-on">Connected</span></span></header>
<div class="shell"><p id="message" role="alert"></p>
<main class="gate"><img src="/logo.png" alt="" width="132" height="132"><p class="kicker" id="kicker">Local network portal</p><h1 id="title">Connect to your console</h1>
<p id="intro">Enter the temporary code shown in Arara. Keep the app open in the library.</p>
<form id="pair"><label id="label" for="code">Connection code</label>
<input id="code" inputmode="numeric" autocomplete="one-time-code" pattern="[0-9]{4}" maxlength="4" placeholder="0000" required>
<button id="connect" class="primary">Connect</button><p class="hint" id="code-hint">4 digits · it changes every time you open the portal</p></form>
<p id="connection" role="status" aria-live="polite"></p></main>
<main class="app"><h1 class="sr" id="app-title">Arara Portal</h1>
<section class="card" id="view-update" aria-live="polite"><div class="update-top"><div><p class="kicker" id="update-kicker">Arara update</p><h1 id="update-title">Update Arara</h1>
<p id="update-meta"></p></div><span class="badge" id="update-badge" hidden><svg class="ico" viewBox="0 0 24 24"><path d="M12 3 5 6v5c0 4.5 3 8.3 7 10 4-1.7 7-5.5 7-10V6z"/><path d="m9 12 2 2 4-4"/></svg><span id="update-verified">Signature verified</span></span></div>
<ol class="steps" id="update-steps">
<li class="done" id="update-step-1"><span class="n">1</span><div><h3 id="update-s1">Connect the browser</h3><p id="update-s1b">Done: this browser is connected to the console.</p></div></li>
<li class="now" id="update-step-2"><span class="n">2</span><div><h3 id="update-s2">Download and install</h3><p id="update-s2b">The package downloads and Xbox Device Portal opens in another tab.</p>
<div class="actions"><button class="primary" id="update-go" disabled>Download and install</button></div><a id="update-package" hidden></a></div></li>
<li id="update-step-3"><span class="n">3</span><div><h3 id="update-s3">Finish in Device Portal</h3><p id="update-s3b"></p>
<div class="actions"><a class="pill" id="update-portal" target="_blank" rel="noopener noreferrer"><svg class="ico" viewBox="0 0 24 24"><path d="M14 4h6v6M20 4l-9 9"/><path d="M18 14v5a1 1 0 0 1-1 1H5a1 1 0 0 1-1-1V7a1 1 0 0 1 1-1h5"/></svg><span id="update-portal-label">Open Device Portal</span></a></div></div></li>
</ol>
<div class="installing" id="update-installing" hidden><div class="spin"></div><h2 id="update-installing-title">Installing the update</h2><p id="update-installing-body"></p>
<button id="update-reconnect">Connect again</button></div>
<p class="keep" id="update-keep"></p><div class="update-foot"><button class="back" id="update-skip">Go to content</button></div></section>
<section class="panel" id="update-banner" hidden><div class="panel-top"><div><h3 id="update-banner-title"></h3><p id="update-banner-body"></p></div>
<button class="primary" id="update-banner-open"></button></div></section>
<div class="view" id="view-content">
<section class="card" id="guide" hidden><div class="head-row"><div class="head"><h2 id="guide-title"></h2><p id="guide-intro"></p></div><div class="head-actions"><button id="guide-expand" type="button" aria-controls="guide-steps"></button><button id="guide-skip" type="button"></button></div></div>
<ol class="steps guide-steps" id="guide-steps">
<li id="guide-games"><span class="n" id="guide-games-n">1</span><div><h3 id="guide-games-h"></h3><p id="guide-games-p"></p><div class="actions"><button type="button" id="guide-games-go"></button></div></div></li>
<li id="guide-switch"><span class="n" id="guide-switch-n">2</span><div><h3 id="guide-switch-h"></h3><p id="guide-switch-p"></p><div class="actions"><button type="button" id="guide-switch-go"></button></div></div></li>
<li id="guide-ps2"><span class="n" id="guide-ps2-n">3</span><div><h3 id="guide-ps2-h"></h3><p id="guide-ps2-p"></p><div class="actions"><button type="button" id="guide-ps2-go"></button></div></div></li>
<li id="guide-psx"><span class="n" id="guide-psx-n">4</span><div><h3 id="guide-psx-h"></h3><p id="guide-psx-p"></p><div class="actions"><button type="button" id="guide-psx-go"></button></div></div></li>
<li id="guide-gow3"><span class="n" id="guide-gow3-n">5</span><div><h3 id="guide-gow3-h"></h3><p id="guide-gow3-p"></p><div class="actions"><button type="button" id="guide-gow3-go"></button></div></div></li>
</ol></section>
<section id="upload" class="card" hidden><button class="back" id="upload-back">← Library</button><div class="head"><h2 id="uploadtitle">Add games</h2><p id="uploadintro">The base game only. Updates and DLC go on each game's own page.</p></div>
<nav class="seg" id="where" role="tablist" hidden><button id="where-internal" role="tab" aria-selected="true">Internal storage</button><button id="where-developer" role="tab" aria-selected="false">Dev storage (D:)</button></nav>
<label class="drop" id="files-zone"><input id="files" type="file" multiple><svg class="ico" viewBox="0 0 24 24"><path d="M12 15V4m0 0L8 8m4-4 4 4"/><path d="M4 15v3a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2v-3"/></svg>
<strong id="fileslabel">Choose games</strong><span id="files-drop">or drop them here</span><span id="game-formats">Switch: NSP, NSZ, XCI, XCZ, NCA, NRO · PS2: CHD, ISO</span><span class="picked" id="files-picked"></span></label>
<details class="formats" id="formats-list"><summary id="formats-summary">Formats by console</summary><ul id="formats-items"></ul></details>
<div class="field" id="iso-platform-field" hidden><label for="iso-platform" id="iso-platform-label">ISO platform</label><select id="iso-platform"><option value="" id="iso-platform-empty">Choose platform</option><option value="ps2">PlayStation 2</option><option value="x360">Xbox 360</option><option value="psp">PSP</option><option value="gc">GameCube</option><option value="wii">Wii</option><option value="ps1">PlayStation</option><option value="dc">Dreamcast</option><option value="saturn">Sega Saturn</option><option value="pcecd">PC Engine CD</option></select><div class="chips" id="console-chips" role="group"></div></div>
<div class="field" id="name-field" hidden><label id="namelabel" for="name">Destination name (one file)</label><input id="name" maxlength="100" autocomplete="off"></div>
<div class="actions"><button id="send" class="primary">Send to console</button><button id="pause">Pause</button><button id="rename">Rename pending file</button>
<button class="danger" id="discard">Discard partial file</button></div>
<div class="panel" id="upload-panel" hidden><div class="panel-top"><p id="job" role="status" aria-live="polite"></p><span class="pct" id="percent"></span></div>
<progress id="progress" max="1" value="0"></progress><div class="stats"><p id="confirmed"></p><p id="rate"></p><p id="eta"></p><p id="queue"></p></div></div>
<ul class="items queue-list" id="queue-list" hidden></ul>
<div class="panel" id="dump-box" hidden><h3 id="dump-title"></h3><p id="dump-hint"></p>
<label class="folder"><input id="dump-folder" type="file" webkitdirectory multiple><span id="dump-pick"></span></label><p id="dump-picked"></p>
<div class="field" id="dump-console-field" hidden><label for="dump-console" id="dump-console-label"></label><select id="dump-console"><option value="ps1">PlayStation</option><option value="saturn">Sega Saturn</option><option value="pcecd">PC Engine CD</option></select></div>
<div class="actions"><button class="primary" id="dump-send"></button><button id="dump-pause"></button><button class="danger" id="dump-discard"></button></div>
<div id="dump-status" hidden><div class="panel-top"><p id="dump-job" role="status" aria-live="polite"></p><span class="pct" id="dump-percent"></span></div>
<progress id="dump-progress" max="1" value="0"></progress><div class="stats"><p id="dump-rate"></p><p id="dump-eta"></p></div></div>
<p id="dump-note" role="status" aria-live="polite"></p></div></section>
<section id="library" class="card" hidden><p id="library-note" role="status" aria-live="polite"></p>
<div id="library-list"><div class="panel tour" id="portal-tour" hidden><h3 id="tour-title"></h3><ul id="tour-list"></ul><div class="actions"><button class="primary" id="tour-ok" type="button"></button></div></div><div class="head-row"><div class="head"><h2 id="library-title">Your library</h2><p id="library-intro">Open a game to manage its updates, DLC and save, or to delete it.</p></div><div class="head-actions"><button id="guide-open" type="button" hidden></button><button class="primary" id="library-add" hidden></button></div></div>
<div class="library-tools" id="library-tools" hidden><label class="search"><svg class="ico" viewBox="0 0 24 24"><circle cx="11" cy="11" r="7"/><path d="m20 20-3.5-3.5"/></svg><input id="library-search" type="search" autocomplete="off" spellcheck="false"></label><nav class="seg minor" id="library-platforms" role="tablist"></nav></div>
<div class="grid" id="games"></div><div class="confirm-back" id="delete-box" hidden><div class="card confirm" role="dialog" aria-modal="true" aria-labelledby="delete-title"><h3 id="delete-title"></h3><p id="delete-what"></p><p id="delete-saves"></p><div class="actions"><button class="danger" id="delete-yes" type="button"></button><button id="delete-export" type="button"></button><button id="delete-no" type="button"></button></div></div></div><p id="library-empty" hidden>No games yet.</p><p id="library-filtered" hidden></p>
<details class="panel" id="save-batch"><summary id="save-batch-title"></summary>
<p id="save-batch-hint"></p><label class="folder"><input id="save-batch-folder" type="file" webkitdirectory multiple><span id="save-batch-pick"></span></label>
<div id="save-batch-review" hidden><ul class="items" id="save-batch-list"></ul><p id="save-batch-summary"></p>
<label><input id="save-batch-confirm" type="checkbox"> <span id="save-batch-confirm-label"></span></label>
<div class="actions"><button class="primary" id="save-batch-send"></button><button id="save-batch-stop" hidden></button></div></div>
<p id="save-batch-note" role="status" aria-live="polite"></p><progress id="save-batch-progress" max="1" value="0" hidden></progress>
<p id="save-batch-rate"></p><p id="save-batch-eta"></p></details></div>
<div id="game" hidden><button class="back" id="game-back">← Library</button>
<div class="hero"><div class="art" id="game-art"></div><div><h2 id="game-name"></h2><p id="game-meta"></p></div></div>
<details class="panel" id="game-edit"><summary id="game-edit-title"></summary>
<label class="field"><span id="game-rename-label"></span><input id="game-rename" maxlength="120" autocomplete="off" spellcheck="false"></label>
<div class="actions"><button class="primary" id="game-rename-save" type="button"></button><button id="game-rename-reset" type="button"></button></div>
<label class="folder"><input id="game-cover-file" type="file" accept="image/png,image/jpeg"><span id="game-cover-pick"></span></label>
<div class="actions"><button id="game-cover-reset" type="button"></button></div>
<div id="cover-search" hidden><label class="field"><span id="cover-search-label"></span><input id="cover-query" maxlength="120" autocomplete="off" spellcheck="false"></label>
<div class="actions"><button id="cover-find" type="button"></button></div><div class="cover-choices" id="cover-choices"></div></div>
<p id="game-edit-note" role="status" aria-live="polite"></p></details>
<div id="ps2-game-tools" hidden><div class="actions"><button id="ps2-game-cards" class="primary" type="button">Memory cards</button></div><p id="ps2-game-note"></p></div>
<div id="classic-game-tools" hidden><div class="head"><h3 id="classic-saves-title"></h3><p id="classic-saves-note"></p></div><ul class="items" id="classic-saves"></ul>
<div class="actions"><button class="primary" id="classic-saves-export" type="button"></button><button class="danger" id="classic-saves-delete" type="button"></button></div>
<label class="drop" id="classic-save-zone"><input id="classic-save-file" type="file"><svg class="ico" viewBox="0 0 24 24"><path d="M12 15V4m0 0L8 8m4-4 4 4"/><path d="M4 15v3a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2v-3"/></svg><strong id="classic-save-pick"></strong><span id="classic-save-drop"></span></label>
<p id="classic-saves-status" role="status" aria-live="polite"></p>
<div id="classic-ra" hidden><div class="head"><h3 id="classic-ra-title"></h3><p id="classic-ra-note"></p></div><ul class="items" id="classic-ra-list"></ul></div></div>
<div id="native-game-tools" hidden><div class="head"><h3 id="native-saves-title"></h3><p id="native-saves-note"></p></div><ul class="items" id="native-saves"></ul></div>
<div id="switch-game-tools"><nav class="seg" role="tablist"><button id="kind-update" role="tab" aria-selected="true">Updates</button><button id="kind-dlc" role="tab" aria-selected="false">DLC</button><button id="kind-save" role="tab" aria-selected="false">Save</button></nav>
<ul class="items" id="items"></ul>
<nav class="seg" id="content-where" role="tablist" hidden><button id="content-where-internal" role="tab" aria-selected="true"><svg class="ico" viewBox="0 0 24 24"><rect x="4" y="4" width="16" height="16" rx="3"/><path d="M9 9h6v6H9z"/></svg><span id="content-where-internal-label">Internal storage</span></button><button id="content-where-developer" role="tab" aria-selected="false"><svg class="ico" viewBox="0 0 24 24"><rect x="3" y="13" width="18" height="7" rx="2"/><path d="M5 13 7.5 5h9L19 13M7 16.5h.01"/></svg><span id="content-where-developer-label">Dev storage (D:)</span></button></nav>
<p id="content-where-hint" hidden></p>
<label class="drop" id="content-zone"><input id="content-files" type="file" accept=".nsp,.xci,.nsz,.xcz" multiple><svg class="ico" viewBox="0 0 24 24"><path d="M12 15V4m0 0L8 8m4-4 4 4"/><path d="M4 15v3a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2v-3"/></svg>
<strong id="content-pick">Choose update NSP, NSZ, XCI or XCZ files</strong><span id="content-drop">or drop them here</span><span class="picked" id="content-picked"></span></label>
<div id="save-pane" hidden><p id="save-intro"></p><div class="actions"><button id="save-download" class="primary">Download save</button></div>
<label class="drop"><input id="save-file" type="file" accept=".zip,.7z,.rar"><svg class="ico" viewBox="0 0 24 24"><path d="M12 15V4m0 0L8 8m4-4 4 4"/><path d="M4 15v3a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2v-3"/></svg>
<strong id="save-pick">Choose the save (.zip, .7z or .rar)</strong><span id="save-drop">or drop it here</span><span class="picked" id="save-picked"></span></label>
<label class="folder" id="save-folder-zone"><input id="save-folder" type="file" webkitdirectory multiple><svg class="ico" viewBox="0 0 24 24"><path d="M3 7a2 2 0 0 1 2-2h4l2 2h8a2 2 0 0 1 2 2v8a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2z"/></svg><span id="save-folder-label"></span></label>
<div id="save-folder-preview" role="status" aria-live="polite" hidden><p id="save-folder-summary"></p><label><input id="save-folder-confirm" type="checkbox"> <span id="save-folder-confirm-label"></span></label></div>
<p id="save-warning"></p><div id="save-error" role="alert" hidden><span id="save-error-text"></span> <button class="link" id="save-error-help" type="button"></button></div>
<div class="actions"><button id="save-send" class="primary">Load save</button><button id="save-help-toggle" type="button"></button></div>
<div id="save-help" hidden><pre id="save-tree"></pre><p id="save-pc"></p><p id="save-rules"></p></div></div>
<div class="actions"><button id="content-send" class="primary">Upload and install</button><button id="content-pause">Pause</button><button class="danger" id="content-discard">Discard partial file</button></div>
<div class="panel" id="content-panel" hidden><div class="panel-top"><p id="content-job" role="status" aria-live="polite"></p><span class="pct" id="content-percent"></span></div>
<progress id="content-progress" max="1" value="0"></progress><div class="stats"><p id="content-rate"></p><p id="content-eta"></p></div></div></div>
<div class="remove-zone"><p id="game-warning"></p><button class="danger" id="game-remove">Delete game</button></div></div></section>
<div class="store"><svg class="ico" viewBox="0 0 24 24"><rect x="3" y="13" width="18" height="7" rx="2"/><path d="M5 13 7.5 5h9L19 13M7 16.5h.01"/></svg><span id="space"></span></div></div>
<div class="view" id="view-nextendo" hidden><section class="card" id="nextendo"><p class="kicker">Nextendo</p><h1 id="nx-title"></h1><p id="nx-intro"></p>
<ol class="steps" id="nx-steps">
<li id="nx-step-1"><span class="n">1</span><div><h3 id="nx-s1"></h3><p id="nx-s1b"></p>
<div class="actions"><a class="pill" id="nx-open" target="_blank" rel="noopener noreferrer" hidden><svg class="ico" viewBox="0 0 24 24"><path d="M14 4h6v6M20 4l-9 9"/><path d="M18 14v5a1 1 0 0 1-1 1H5a1 1 0 0 1-1-1V7a1 1 0 0 1 1-1h5"/></svg><span id="nx-open-label"></span></a></div></div></li>
<li id="nx-step-2"><span class="n">2</span><div><h3 id="nx-s2"></h3><p id="nx-s2b"></p></div></li>
<li id="nx-step-3"><span class="n">3</span><div><h3 id="nx-s3"></h3>
<div class="field"><label id="nx-label" for="nx-url"></label><input id="nx-url" maxlength="2048" autocomplete="off" autocapitalize="off" autocorrect="off" spellcheck="false" inputmode="url" placeholder="http://127.0.0.1/callback?code=…"></div>
<div class="actions"><button class="primary" id="nx-send"></button></div></div></li>
</ol><p id="nx-note" role="status" aria-live="polite"></p></section></div>
<div class="view" id="view-system" hidden><section class="card" id="system-check" hidden><div class="head"><h2 id="check-title">What each emulator needs</h2><p id="check-intro"></p></div><ul class="checklist" id="check-list"></ul></section><nav class="seg" role="tablist"><button id="cat-switch" role="tab" aria-selected="true">Nintendo Switch</button><button id="cat-ps2" role="tab" aria-selected="false" hidden>PlayStation 2</button><button id="cat-profile" role="tab" aria-selected="false" hidden>Profile and data</button><button id="cat-logs" role="tab" aria-selected="false">Support</button></nav>
<nav class="seg minor" id="switch-nav" role="tablist"><button id="cat-keys" role="tab" aria-selected="true">Keys</button><button id="cat-firmware" role="tab" aria-selected="false">Firmware</button><button id="cat-amiibo" role="tab" aria-selected="false" hidden>Amiibo</button></nav>
<section id="system-upload" class="card" hidden><div class="head"><div class="titled"><h2 id="system-title">Keys</h2><span id="system-state" class="state" hidden></span></div><p id="system-intro">Everything is checked before installing. Your current files stay until you confirm.</p></div>
<article class="sub" id="keys-pane"><h3 id="keys-title" class="sr">Import keys</h3><p id="keys-help">ZIP or prod.keys / title.keys.</p>
<label class="drop"><input id="keys-files" type="file" accept=".keys,.zip" multiple><svg class="ico" viewBox="0 0 24 24"><path d="M12 15V4m0 0L8 8m4-4 4 4"/><path d="M4 15v3a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2v-3"/></svg>
<strong id="keys-pick">Choose files</strong><span id="keys-drop">or drop them here</span><span class="picked" id="keys-picked"></span></label>
<button id="keys-send" class="primary">Upload and review</button></article>
<article class="sub" id="firmware-pane" hidden><h3 id="firmware-title" class="sr">Import firmware</h3><p id="firmware-help">ZIP or multiple NCA files.</p>
<label class="drop"><input id="firmware-files" type="file" accept=".zip,.nca" multiple><svg class="ico" viewBox="0 0 24 24"><path d="M12 15V4m0 0L8 8m4-4 4 4"/><path d="M4 15v3a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2v-3"/></svg>
<strong id="firmware-pick">Choose files</strong><span id="firmware-drop">or drop them here</span><span class="picked" id="firmware-picked"></span></label>
<label class="folder"><input id="firmware-folder" type="file" webkitdirectory multiple><svg class="ico" viewBox="0 0 24 24"><path d="M3 7a2 2 0 0 1 2-2h4l2 2h8a2 2 0 0 1 2 2v8a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2z"/></svg><span id="firmware-folder-label">Or choose an extracted folder</span></label>
<button id="firmware-send" class="primary">Upload and review</button></article>
<div class="panel" id="system-panel" hidden><div class="panel-top"><p id="system-job" role="status" aria-live="polite"></p><span class="pct" id="system-percent"></span></div><progress id="system-progress" max="1" value="0"></progress>
<div id="system-review" class="review" hidden><p id="system-versions"></p><p id="system-warnings"></p>
<label id="system-warning-row"><input id="system-warning-accept" type="checkbox"><span id="system-warning-label">I understand and accept these warnings.</span></label>
<button id="system-confirm" class="primary">Confirm installation</button></div></div><button id="system-cancel" class="danger">Cancel and discard system import</button></section>
<div id="view-amiibo" hidden><section id="amiibo" class="card"><nav class="seg minor" role="tablist"><button id="amiibo-tab-list" role="tab" aria-selected="true"></button><button id="amiibo-tab-add" role="tab" aria-selected="false"></button><button id="amiibo-tab-key" role="tab" aria-selected="false"></button></nav><p id="amiibo-note" role="status" aria-live="polite"></p>
<div id="amiibo-pane-list"><div class="head"><h2 id="amiibo-list-title"></h2><p id="amiibo-intro"></p></div>
<div class="amiibo-tools" id="amiibo-tools"><input id="amiibo-search" type="search" autocomplete="off"><button id="amiibo-sort"></button></div>
<p id="amiibo-count"></p><ul class="items" id="amiibo-items"></ul></div>
<div id="amiibo-pane-add" hidden><div class="head"><h2 id="amiibo-add-title"></h2><p id="amiibo-add-help"></p></div>
<label class="drop"><input id="amiibo-files" type="file" accept=".bin" multiple><svg class="ico" viewBox="0 0 24 24"><path d="M12 15V4m0 0L8 8m4-4 4 4"/><path d="M4 15v3a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2v-3"/></svg>
<strong id="amiibo-pick"></strong><span id="amiibo-drop"></span><span class="picked" id="amiibo-picked"></span></label>
<div class="actions"><button id="amiibo-send" class="primary"></button></div><ul class="items" id="amiibo-results"></ul></div>
<div id="amiibo-pane-key" hidden><div class="head"><h2 id="amiibo-key-title"></h2><p id="amiibo-key-help"></p></div><p id="amiibo-key-status"></p>
<label class="drop"><input id="amiibo-key-file" type="file" accept=".bin"><svg class="ico" viewBox="0 0 24 24"><circle cx="8" cy="15" r="4"/><path d="M11 12l9-9M17 6l3 3M14 9l2 2"/></svg>
<strong id="amiibo-key-pick"></strong><span class="picked" id="amiibo-key-picked"></span></label>
<div class="actions"><button id="amiibo-key-send" class="primary"></button><button class="danger" id="amiibo-key-remove"></button></div></div></section></div>
<section class="card" id="ps2-import" hidden><div class="head"><h2 id="ps2-import-title">PlayStation 2</h2><p id="ps2-import-hint">BIOS and memory cards</p></div>
<div class="panel ps2-status"><p id="ps2-bios-status" role="status"></p><p id="ps2-cards-status" role="status"></p></div><div class="field"><label for="ps2-import-kind" id="ps2-kind-label">Type</label><select id="ps2-import-kind"><option value="ps2bios">BIOS</option><option value="psxbios">Classic console BIOS (PS1, Saturn, PC Engine CD)</option><option value="ps2card">Memory card</option><option value="ps2hdd">HDD image (.raw)</option><option value="ps2usb">USB image</option></select></div>
<label class="drop"><input id="ps2-import-file" type="file" accept=".bin,.rom"><strong id="ps2-import-pick">Choose file</strong><span class="picked" id="ps2-picked"></span></label><div class="actions"><button class="primary" id="ps2-import-send">Import</button><button id="ps2-import-pause">Pause</button><button class="danger" id="ps2-import-discard">Discard partial</button></div><p id="ps2-import-note" role="status" aria-live="polite"></p><p id="ps2-import-rate"></p><p id="ps2-import-eta"></p>
<div class="panel"><h3 id="ps2-step-one">Memory cards</h3><div class="actions"><button id="ps2-wizard-import" class="primary" type="button">Import saves</button><button id="ps2-wizard-export" type="button">Export saves</button><button id="ps2-cards-list" type="button">Manage memory cards</button></div><div id="ps2-card-export" class="ps2-card-manager" hidden><p id="ps2-wizard-step" role="status"></p><ul id="ps2-card-items" class="items"></ul><p id="ps2-card-note" role="status" aria-live="polite"></p></div></div></section>
<div class="stack" id="view-profiles" hidden><div class="head"><h2 id="profile-title">Profile</h2><p id="profile-intro"></p></div>
<section class="card" id="profile-avatar-pane" hidden><div class="head"><h3 id="avatar-title">Profile photo</h3><p id="avatar-intro"></p></div>
<label class="drop"><input type="file" id="avatar-file" accept="image/jpeg,image/png,image/webp"><svg class="ico" viewBox="0 0 24 24"><circle cx="12" cy="9" r="4"/><path d="M4 20c1.5-4 4.5-6 8-6s6.500 2 8 6"/></svg><strong id="avatar-pick">Choose photo</strong><span>JPG, PNG, WebP · 10 MB</span></label>
<div class="avatar-editor" id="avatar-editor" hidden><canvas id="avatar-preview" width="256" height="256"></canvas>
<div class="sliders"><label for="avatar-zoom" id="avatar-zoom-label">Zoom</label><input id="avatar-zoom" type="range" min="1" max="3" step="0.05" value="1">
<label for="avatar-x" id="avatar-x-label">Horizontal</label><input id="avatar-x" type="range" min="0" max="100" value="50">
<label for="avatar-y" id="avatar-y-label">Vertical</label><input id="avatar-y" type="range" min="0" max="100" value="50"></div></div>
<div class="actions"><button class="primary" id="avatar-send" disabled>Send photo</button><button id="avatar-cancel" disabled>Cancel</button></div>
<p id="avatar-note" role="status" aria-live="polite"></p></section>
<section class="card" id="recap-card" hidden><div class="head"><h3 id="recap-title"></h3><p id="recap-intro"></p></div><button id="profile-recap" class="primary">Download image</button></section>
<section class="card"><div class="head"><h3 id="backup-title"></h3><p id="backup-intro"></p></div>
<button id="profile-export">Export active profile</button>
<label class="drop small"><input type="file" accept=".araraprofile" id="profile-file"><strong id="profile-pick">Choose profile backup</strong><span class="picked" id="profile-picked"></span></label>
<div class="actions"><button class="primary" id="profile-import">Send backup</button><button id="profile-cancel">Cancel</button></div>
<progress id="profile-progress" max="1" value="0" hidden></progress><p id="profile-note" role="status" aria-live="polite"></p></section></div>
<section class="card" id="log-export" hidden>
<h2 id="logs-title"></h2><p id="logs-help"></p>
<div class="actions"><button id="logs-download" class="primary"></button><button id="logs-cancel" hidden></button>
<a id="logs-file" hidden></a></div><progress id="logs-progress" max="1" value="0" hidden></progress>
<p id="logs-status" role="status" aria-live="polite"></p>
</section><section class="card" id="ra-card" hidden><div class="head"><div class="titled"><h2>RetroAchievements</h2><span id="ra-state" class="state" hidden></span></div><p id="ra-intro"></p></div>
<form id="ra-form"><label class="field"><span id="ra-user-label"></span><input id="ra-user" autocomplete="username" maxlength="64" spellcheck="false" required></label><label class="field"><span id="ra-pass-label"></span><input id="ra-pass" type="password" autocomplete="current-password" maxlength="256" required></label><div class="actions"><button class="primary" id="ra-in" type="submit"></button></div></form>
<div id="ra-signed" hidden><label class="check"><input id="ra-hardcore" type="checkbox"> <span id="ra-hardcore-label"></span></label><div class="actions"><button id="ra-out" type="button"></button></div></div><p id="ra-note" role="status" aria-live="polite"></p></section>
</div>
</main>
</div>
<footer><svg class="ico" viewBox="0 0 24 24"><rect x="5" y="11" width="14" height="9" rx="2"/><path d="M8 11V8a4 4 0 0 1 7.5-2"/></svg><span id="privacy">A direct link to your Xbox, only on your network. Not encrypted: use a network you trust.</span></footer>
<script>
'use strict';
const $=id=>document.getElementById(id),lang=navigator.language.toLowerCase(),es=lang.startsWith('es'),pt=lang.startsWith('pt');
const words=pt?{
 title:'Conecte-se ao seu console',intro:'Digite o código temporário que o Arara mostra. Mantenha o app aberto na biblioteca.',label:'Código de conexão',connect:'Conectar',
 uploadtitle:'Adicionar jogos',uploadintro:'Só o jogo base. Atualizações e DLC você envia na página de cada jogo.','where-internal':'Armazenamento interno','where-developer':'Armazenamento dev (D:)',fileslabel:'Selecionar arquivos NSP, NSZ, XCI, XCZ, NCA, NRO, CHD, XEX ou ISO',
 namelabel:'Nome de destino (um único arquivo)',send:'Enviar para o console',resume:'Retomar envio',rename:'Renomear arquivo pendente',pause:'Pausar',discard:'Apagar arquivo parcial',
 kicker:'Portal da rede local','status-off':'Desconectado','status-on':'Conectado','code-hint':'4 dígitos · muda cada vez que você abre o portal','files-drop':'ou arraste-os para cá',files:'arquivos',
 privacy:'Ligação direta com o seu Xbox, só na sua rede. Sem criptografia: use em uma rede de confiança.',ok:'Conexão estabelecida.',bad:'Código incorreto ou expirado. Gere outro no Arara.',
 lost:'A conexão foi encerrada. Conecte-se de novo pelo Arara; o progresso confirmado é mantido.',free:'Espaço livre',confirmed:'Confirmado',
 speed:'Velocidade',eta:'Tempo restante',queue:'Na fila',choose:'Selecione um ou mais arquivos NSP, NSZ, XCI, XCZ, NCA, NRO, CHD, XEX ou ISO.',same:'Há outro arquivo pendente. Selecione o mesmo arquivo para retomá-lo ou apague a transferência parcial.',
 receiving:'Recebendo',paused:'Pausado. Selecione o mesmo arquivo para continuar.',ready:'Aguardando validação',validating:'Validando arquivo',publishing:'Adicionando à biblioteca',complete:'Instalado na biblioteca',
 busy:'Aguarde o fim da operação no Arara.',exists:'Esse nome já existe. Altere o nome de destino e tente de novo.',space:'Não há espaço suficiente.',
 file:'Nome ou arquivo inválido. Selecione um NSP, NSZ, XCI, XCZ, NCA, NRO, CHD, XEX ou ISO.',base:'Somente jogos base são aceitos; não atualizações, DLC nem pacotes mistos.',
 nsp:'A estrutura do arquivo é inválida.',solid:'NSZ/XCZ com compressão sólida não é compatível. Use um com compressão em blocos.',incomplete:'O arquivo está incompleto.',psx_bin:'Esse .bin não é um disco de PlayStation inteiro. Envie um .bin de uma faixa (MODE2/2352), um PBP ou um CHD.',psx_single_file:'Aqui vai um arquivo só: BIN, PBP ou CHD. Para um CUE ou M3U com as faixas, envie a pasta do jogo em Jogos em pasta, mais abaixo.',disc_single_file:'Aqui vai um arquivo só: CDI ou CHD. Para um GDI com as faixas, envie a pasta do jogo em Jogos em pasta, mais abaixo.',keys:'Não foi possível ler os metadados. Verifique as chaves do seu console e o arquivo.',
 disk:'Não foi possível gravar ou publicar o arquivo.',interrupted:'Transferência interrompida. Você pode retomar a partir do progresso confirmado.',
 partial:'Há uma transferência pendente. Retome ou apague.',recovery:'Não foi possível recuperar o arquivo parcial. Apague-o antes de iniciar outro.',unavailable:'A importação não está disponível no momento.',destination:'O armazenamento dev (D:) não está disponível. Escolha o armazenamento interno.',
 attempts:'Tentativas demais. Aguarde um minuto.',version:'Versão de transferência incompatível. Recarregue a página.',idle:'Pronto para importar.'
}:es?{
 title:'Conecta con tu consola',intro:'Introduce el código temporal que muestra Arara. Mantén la app abierta en la biblioteca.',label:'Código de conexión',connect:'Conectar',
 uploadtitle:'Añadir juegos',uploadintro:'Solo el juego base. Las actualizaciones y DLC se envían en la página de cada juego.','where-internal':'Almacenamiento interno','where-developer':'Almacenamiento dev (D:)',fileslabel:'Seleccionar archivos NSP, NSZ, XCI, XCZ, NCA, NRO, CHD, XEX o ISO',
 namelabel:'Nombre de destino (un solo archivo)',send:'Enviar a la consola',resume:'Reanudar envío',rename:'Renombrar archivo pendiente',pause:'Pausar',discard:'Eliminar archivo parcial',
 kicker:'Portal de red local','status-off':'Sin conectar','status-on':'Conectado','code-hint':'4 dígitos · cambia cada vez que abres el portal','files-drop':'o arrástralos aquí',files:'archivos',
 privacy:'Conexión directa con tu Xbox, solo en tu red. Sin cifrado: úsala en una red de confianza.',ok:'Conexión establecida.',bad:'Código incorrecto o caducado. Genera otro en Arara.',
 lost:'La conexión se ha cerrado. Vuelve a conectarte desde Arara; el progreso confirmado se conserva.',free:'Espacio libre',confirmed:'Confirmado',
 speed:'Velocidad',eta:'Tiempo restante',queue:'En cola',choose:'Selecciona uno o varios archivos NSP, NSZ, XCI, XCZ, NCA, NRO, CHD, XEX o ISO.',same:'Hay un archivo pendiente distinto. Selecciona el mismo archivo para reanudarlo o elimina la transferencia parcial.',
 receiving:'Recibiendo',paused:'En pausa. Selecciona el mismo archivo para continuar.',ready:'Esperando a validar',validating:'Validando archivo',publishing:'Añadiendo a la biblioteca',complete:'Instalado en la biblioteca',
 busy:'Espera a que termine la operación en Arara.',exists:'Ese nombre ya existe. Cambia el nombre de destino y vuelve a intentarlo.',space:'No hay espacio suficiente.',
 file:'Nombre o archivo no válido. Selecciona un NSP, NSZ, XCI, XCZ, NCA, NRO, CHD, XEX o ISO.',base:'Solo se admiten juegos base; no actualizaciones, DLC ni paquetes mezclados.',
 nsp:'La estructura del archivo no es válida.',solid:'Los NSZ/XCZ con compresión sólida no son compatibles. Usa uno comprimido por bloques.',incomplete:'El archivo está incompleto.',psx_bin:'Ese .bin no es un disco de PlayStation entero. Envía un .bin de una pista (MODE2/2352), un PBP o un CHD.',psx_single_file:'Aquí va un solo archivo: BIN, PBP o CHD. Para un CUE o M3U con sus pistas, envía la carpeta del juego en Juegos en carpeta, más abajo.',disc_single_file:'Aquí va un solo archivo: CDI o CHD. Para un GDI con sus pistas, envía la carpeta del juego en Juegos en carpeta, más abajo.',keys:'No se pueden leer sus metadatos. Revisa las claves de tu consola y el archivo.',
 disk:'No se pudo escribir o publicar el archivo.',interrupted:'Transferencia interrumpida. Puedes reanudar desde el progreso confirmado.',
 partial:'Hay una transferencia pendiente. Reanúdala o elimínala.',recovery:'No se pudo recuperar el parcial. Elimínalo antes de iniciar otro.',unavailable:'La importación no está disponible en este momento.',destination:'El almacenamiento dev (D:) no está disponible. Elige el almacenamiento interno.',
 attempts:'Demasiados intentos. Espera un minuto.',version:'Versión de transferencia incompatible. Recarga la página.',idle:'Listo para importar.'
}:{ok:'Connected.',bad:'Incorrect or expired code. Generate another in Arara.',lost:'Connection closed. Reconnect in Arara; confirmed progress is retained.',
 send:'Send to console',resume:'Resume upload',free:'Free space','where-internal':'Internal storage','where-developer':'Dev storage (D:)',confirmed:'Confirmed',speed:'Speed',eta:'Time left',queue:'Queued',choose:'Choose one or more NSP, NSZ, XCI, XCZ, NCA, NRO, CHD, XEX or ISO files.',files:'files',
 same:'A different file is pending. Select the same file to resume, or discard the partial upload.',receiving:'Receiving',paused:'Paused. Select the same file to continue.',
 ready:'Waiting for validation',validating:'Validating file',publishing:'Adding to library',complete:'Installed in your library',busy:'Wait for the operation in Arara to finish.',
 exists:'This destination already exists. Change its name and try again.',space:'Not enough free space.',file:'Invalid filename or file. Choose an NSP, NSZ, XCI, XCZ, NCA, NRO, CHD, XEX or ISO file.',
 base:'Base games only; updates, DLC and mixed packages are not supported.',nsp:'Invalid file structure.',solid:'Solid-compressed NSZ/XCZ is not supported. Use a block-compressed one.',incomplete:'The file is incomplete.',psx_bin:'That .bin is not a whole PlayStation disc. Send a single-track .bin (MODE2/2352), a PBP or a CHD.',psx_single_file:'This takes one file: BIN, PBP or CHD. For a CUE or M3U with its tracks, send the game\'s folder under Games in a folder, below.',disc_single_file:'This takes one file: CDI or CHD. For a GDI with its tracks, send the game\'s folder under Games in a folder, below.',
 keys:'Cannot read its metadata. Check your console keys and the file.',disk:'Could not write or publish this file.',
 interrupted:'Transfer interrupted. You can resume from confirmed progress.',partial:'An upload is pending. Resume or discard it.',
 recovery:'Cannot recover the partial file. Discard it before starting another.',unavailable:'Import is currently unavailable.',destination:'Dev storage (D:) is not available. Choose internal storage.',
 attempts:'Too many attempts. Wait one minute.',version:'Incompatible upload version. Reload this page.',idle:'Ready to import.'};
if(es||pt){document.documentElement.lang=pt?'pt-BR':'es';for(const id of ['title','intro','label','connect','uploadtitle','uploadintro','fileslabel','namelabel','send','rename','pause','discard','privacy',
 'kicker','status-off','status-on','code-hint','files-drop','where-internal','where-developer'])$(id).textContent=words[id];}
const labels=pt?{'tab-games':'Jogos','tab-system':'Sistema','cat-keys':'Chaves','cat-logs':'Logs e suporte','cat-profile':'Perfil e dados'}
:es?{'tab-games':'Juegos','tab-system':'Sistema','cat-keys':'Claves','cat-logs':'Registros y soporte','cat-profile':'Perfil y datos'}:{'cat-logs':'Logs and support'};
const nav=pt?{add:'Adicionar jogos',uploading:'Envio em andamento'}:es?{add:'Añadir juegos',uploading:'Subida en curso'}:{add:'Add games',uploading:'Upload in progress'};
for(const [id,text]of Object.entries(labels))$(id).textContent=text;
if(es||pt)document.title='Portal Arara';
// The header's tabs, one view each; one is shown.
const tabs=[['tab-games','view-content'],['tab-nextendo','view-nextendo'],['tab-system','view-system']];
function choose(group,chosen){for(const [button,view]of group){$(button).ariaSelected=String(button===chosen);$(view).hidden=button!==chosen;}}
const needsFiles=[['send',['files']],['content-send',['content-files']],['save-send',['save-file','save-folder']],['keys-send',['keys-files']],['firmware-send',['firmware-files','firmware-folder']],
 ['ps2-import-send',['ps2-import-file']],['amiibo-send',['amiibo-files']],['amiibo-key-send',['amiibo-key-file']]];
for(const [,inputs]of needsFiles)for(const id of inputs)$(id).addEventListener('change',()=>setTimeout(render));
for(const [button]of tabs)$(button).addEventListener('click',()=>{
 const again=$(button).ariaSelected==='true';choose(tabs,button);$('message').textContent='';
 // A finished sign-in's answer stays until the player moves on.
 if(button!=='tab-nextendo'&&nxDone){nxDone=false;renderNextendo();}
 // Games pressed again, from a game or from importing, is the way back to the library.
 if(button==='tab-system'&&systemPane==='amiibo')loadAmiibo();
 if(button==='tab-games'&&again&&state.library){gameId='';armed='';choosePane('library');}
});
choose(tabs,'tab-games');
const switchPanes=['keys','firmware','amiibo'];
function openSystem(kind){systemPane=kind;if(switchPanes.includes(kind))switchPane=kind;$('message').textContent='';render();if(kind==='amiibo')loadAmiibo();if(kind==='profile')refreshProfiles();}
for(const kind of [...switchPanes,'ps2','profile','logs'])$('cat-'+kind).addEventListener('click',()=>openSystem(kind));
$('cat-switch').addEventListener('click',()=>{if(!switchPanes.includes(systemPane))openSystem(switchPane);});
const selectedChunk=Number(new URLSearchParams(location.search).get('chunk'));
const chunk=(selectedChunk===4||selectedChunk===16||selectedChunk===64?selectedChunk:16)*1048576;
let session='',timer,state={},running=false,stopped=false,currentXHR=null,currentId='',rates=[],pane='library',contentRunning=false,where='internal';
let dumpRunning=false,dumpStopped=false,dumpPlan=null,nativeSaves=null;
let systemPane='keys',switchPane='keys',systemRunning=false,systemReviewId='',saveDownloading=false;
let gameProgress=null;
function clearPs2Notice(){for(const id of ['ps2-import-note','ps2-import-rate','ps2-import-eta'])$(id).textContent='';}
const delay=ms=>new Promise(r=>setTimeout(r,ms)),mib=n=>(n/1048576).toFixed(1),reason=e=>words[e.message]||words.interrupted;
const size=n=>n>=1073741824?(n/1073741824).toFixed(2)+' GiB':mib(n)+' MiB',percent=(done,total)=>total?Math.floor(100*Math.min(1,done/total))+' %':'';
// What a drop zone holds: the file's name, or how many and their total size.
function picked(output,input){
 const list=Array.from($(input).files||[]),total=list.reduce((sum,f)=>sum+f.size,0);
 $(output).textContent=!list.length?'':(list.length===1?list[0].name:list.length+' '+words.files)+' · '+size(total);
}
function formatDuration(value){
 if(!Number.isFinite(value))return '—';
 const total=Math.max(0,Math.ceil(value)),hours=Math.floor(total/3600),minutes=Math.floor(total%3600/60),seconds=total%60;
 return (hours?hours+' h ':'')+(hours||minutes?minutes+' min ':'')+seconds+' s';
}
function headers(extra={}){return {Authorization:'Bearer '+session,'Tus-Resumable':'1.0.0',...extra};}
async function api(path,options={}){
 const response=await fetch(path,{...options,headers:headers(options.headers||{})});
 if(response.status===401){throw Error('lost');}
 if(!response.ok){let error='interrupted';try{error=(await response.json()).error||error;}catch{}throw Error(error);}
 return response;
}
const profileWords=pt?{tab:'Perfil',title:'Seu perfil',intro:'As mudanças valem para o perfil em uso no Arara.',recap_title:'Retrospectiva',recap_intro:'Uma imagem com seu tempo de jogo e os mais jogados, sem o seu nome, pronta para compartilhar.',backup_title:'Cópia de segurança',backup_intro:'Guarda conquistas, imagens e histórico em um arquivo. Os saves dos jogos não entram.',download:'Exportar perfil ativo',pick:'Selecionar backup',send:'Enviar backup',cancel:'Cancelar',review:'Confirme a restauração no console.',complete:'Perfil restaurado.',failed:'Backup recusado. Confira o arquivo.',receiving:'Enviando…',applying:'Restaurando…',idle:'',choose:'Selecione um backup de até 64 MiB.',recap:'Baixar imagem',recap_none:'A retrospectiva ainda está vazia. Jogue um pouco e tente de novo.'}:
es?{tab:'Perfil',title:'Tu perfil',intro:'Los cambios valen para el perfil en uso en Arara.',recap_title:'Retrospectiva',recap_intro:'Una imagen con tu tiempo de juego y los más jugados, sin tu nombre, lista para compartir.',backup_title:'Copia de seguridad',backup_intro:'Guarda logros, imágenes e historial en un archivo. Las partidas de los juegos no se incluyen.',download:'Exportar perfil activo',pick:'Seleccionar copia',send:'Enviar copia',cancel:'Cancelar',review:'Confirma la restauración en la consola.',complete:'Perfil restaurado.',failed:'Copia rechazada. Comprueba el archivo.',receiving:'Enviando…',applying:'Restaurando…',idle:'',choose:'Selecciona una copia de hasta 64 MiB.',recap:'Descargar imagen',recap_none:'La retrospectiva aún está vacía. Juega un poco y vuelve a intentarlo.'}:
{tab:'Profile',title:'Your profile',intro:'Changes apply to the profile in use in Arara.',recap_title:'Recap',recap_intro:'An image of your play time and most played games, without your name, ready to share.',backup_title:'Backup',backup_intro:'Keeps achievements, images and history in one file. Game saves are not included.',download:'Export active profile',pick:'Choose backup',send:'Send backup',cancel:'Cancel',review:'Confirm the restore on your console.',complete:'Profile restored.',failed:'Backup refused. Check the file.',receiving:'Sending…',applying:'Restoring…',idle:'',choose:'Choose a backup up to 64 MiB.',recap:'Download image',recap_none:'The recap is still empty. Play a little and try again.'};
for(const [id,key] of [['tab-profiles','tab'],['recap-title','recap_title'],['recap-intro','recap_intro'],['backup-title','backup_title'],['backup-intro','backup_intro'],['profile-title','title'],['profile-intro','intro'],['profile-export','download'],['profile-recap','recap'],['profile-pick','pick'],['profile-import','send'],['profile-cancel','cancel']])$(id).textContent=profileWords[key];
const avatarWords=pt?{title:'Foto de perfil',intro:'Escolha e ajuste a foto. Confirme no Arara para aplicar ao perfil ativo.',pick:'Escolher foto',zoom:'Zoom',x:'Horizontal',y:'Vertical',send:'Enviar foto',cancel:'Cancelar',review:'Confirme a foto no console.',complete:'Foto atualizada.',failed:'Não foi possível enviar a foto.',invalid:'Escolha JPG, PNG ou WebP de até 10 MB.'}:es?{title:'Foto de perfil',intro:'Ajusta la foto y confirma en Arara para aplicarla al perfil activo.',pick:'Elegir foto',zoom:'Zoom',x:'Horizontal',y:'Vertical',send:'Enviar foto',cancel:'Cancelar',review:'Confirma la foto en la consola.',complete:'Foto actualizada.',failed:'No se pudo enviar la foto.',invalid:'Elige JPG, PNG o WebP de hasta 10 MB.'}:{title:'Profile photo',intro:'Choose and crop a photo. Confirm on Arara to apply to the active profile.',pick:'Choose photo',zoom:'Zoom',x:'Horizontal',y:'Vertical',send:'Send photo',cancel:'Cancel',review:'Confirm the photo on your console.',complete:'Photo updated.',failed:'Could not send photo.',invalid:'Choose a JPG, PNG or WebP up to 10 MB.'};
for(const [id,key] of [['avatar-title','title'],['avatar-intro','intro'],['avatar-pick','pick'],['avatar-zoom-label','zoom'],['avatar-x-label','x'],['avatar-y-label','y'],['avatar-send','send'],['avatar-cancel','cancel']])$(id).textContent=avatarWords[key];
let avatarBitmap=null,avatarBusy=false,avatarPhase='idle',avatarGeneration=0;
function drawAvatar(){
 const ctx=$('avatar-preview').getContext('2d',{willReadFrequently:true});
 ctx.fillStyle='#25282c';ctx.fillRect(0,0,256,256);
 if(!avatarBitmap)return;
 const z=Number($('avatar-zoom').value),side=Math.min(avatarBitmap.width,avatarBitmap.height)/z;
 const x=(avatarBitmap.width-side)*Number($('avatar-x').value)/100;
 const y=(avatarBitmap.height-side)*Number($('avatar-y').value)/100;
 ctx.drawImage(avatarBitmap,x,y,side,side,0,0,256,256);
}
function renderAvatar(){
 $('profile-avatar-pane').hidden=!state.profile_avatar||!session;
 $('avatar-send').disabled=avatarBusy||!avatarBitmap||avatarPhase==='review';
 $('avatar-cancel').disabled=avatarBusy||avatarPhase!=='review';$('avatar-cancel').hidden=$('avatar-cancel').disabled;
 $('avatar-editor').hidden=!avatarBitmap;$('avatar-send').hidden=!avatarBitmap;
}
$('avatar-file').addEventListener('change',async()=>{
 const gen=++avatarGeneration;const file=$('avatar-file').files[0];
 if(avatarBitmap){avatarBitmap.close();avatarBitmap=null;}drawAvatar();renderAvatar();
 if(!file)return;
 if(file.size>10*1048576||!['image/jpeg','image/png','image/webp'].includes(file.type)){$('avatar-note').textContent=avatarWords.invalid;return;}
 try{
  const image=await createImageBitmap(file,{imageOrientation:'from-image'});
  if(gen!==avatarGeneration){image.close();return;}
  if(!image.width||!image.height||image.width*image.height>40000000){image.close();throw Error('dimensions');}
  avatarBitmap=image;$('avatar-zoom').value=1;$('avatar-x').value=50;$('avatar-y').value=50;
  $('avatar-note').textContent='';drawAvatar();
 }catch{if(gen===avatarGeneration)$('avatar-note').textContent=avatarWords.invalid;}
 renderAvatar();
});
for(const id of ['avatar-zoom','avatar-x','avatar-y'])$(id).addEventListener('input',drawAvatar);
$('avatar-send').addEventListener('click',async()=>{
 if(avatarBusy||!avatarBitmap||avatarPhase==='review')return;
 avatarBusy=true;renderAvatar();
 try{
  drawAvatar();const data=$('avatar-preview').getContext('2d').getImageData(0,0,256,256).data;
  await api('/api/v1/profiles/avatar',{method:'POST',headers:{'Content-Type':'application/octet-stream'},body:data});
  avatarPhase='review';$('avatar-note').textContent=avatarWords.review;
 }catch{$('avatar-note').textContent=avatarWords.failed;}
 finally{avatarBusy=false;renderAvatar();}
});
$('avatar-cancel').addEventListener('click',async()=>{
 if(avatarBusy)return;avatarBusy=true;renderAvatar();
 try{await api('/api/v1/profiles/avatar',{method:'DELETE'});avatarPhase='idle';$('avatar-note').textContent='';}
 catch{$('avatar-note').textContent=avatarWords.failed;}
 finally{avatarBusy=false;renderAvatar();}
});
async function refreshAvatar(){
 if(!session||!state.profile_avatar||avatarBusy)return;
 try{
  const next=(await(await api('/api/v1/profiles/avatar')).json()).phase;
  if(next!==avatarPhase){avatarPhase=next;$('avatar-note').textContent=avatarWords[next]||'';}
  renderAvatar();
 }catch{}
}
let profileBusy=false,profileState={};
function renderProfiles(){
 // The profile and its backup are Sistema's "Profile and data" page: the Portal has two tabs.
 $('tab-profiles').hidden=true;$('cat-profile').hidden=!session||!state.profiles;
 $('view-profiles').hidden=!session||!state.profiles||systemPane!=='profile';
 const pending=['receiving','review','applying'].includes(profileState.phase);
 $('profile-import').disabled=profileBusy||pending||!$('profile-file').files?.length;
 $('profile-export').disabled=profileBusy||pending;
 $('recap-card').hidden=!state.profile_recap;$('profile-recap').disabled=profileBusy||pending;
 $('profile-cancel').disabled=profileBusy||!['receiving','review','failed'].includes(profileState.phase);
 $('profile-cancel').hidden=$('profile-cancel').disabled;$('profile-progress').hidden=!pending;
 $('profile-progress').value=profileState.total?Math.min(1,profileState.received/profileState.total):0;
 $('profile-note').textContent=profileWords[profileState.phase]||'';
 renderAvatar();
}
async function refreshProfiles(){
 if(!session||!state.profiles)return;
 try{profileState=await(await api('/api/v1/profiles/status')).json();renderProfiles();await refreshAvatar();}catch{}
}
$('profile-export').addEventListener('click',async()=>{
 if(profileBusy)return;profileBusy=true;renderProfiles();
 try{
  const blob=await(await api('/api/v1/profiles/export')).blob();
  const url=URL.createObjectURL(blob),link=document.createElement('a');
  link.href=url;link.download='arara-profile.araraprofile';document.body.append(link);link.click();link.remove();
  setTimeout(()=>URL.revokeObjectURL(url),60000);
 }catch{ $('message').textContent=profileWords.failed; }
 finally{profileBusy=false;renderProfiles();}
});
$('profile-recap').addEventListener('click',async()=>{
 if(profileBusy)return;profileBusy=true;renderProfiles();$('message').textContent='';
 try{
  const blob=await(await api('/api/v1/profiles/recap.png')).blob();
  const url=URL.createObjectURL(blob),link=document.createElement('a');
  link.href=url;link.download='arara-retrospectiva.png';document.body.append(link);link.click();link.remove();
  setTimeout(()=>URL.revokeObjectURL(url),60000);
 }catch{ $('message').textContent=profileWords.recap_none; }
 finally{profileBusy=false;renderProfiles();}
});
$('profile-import').addEventListener('click',async()=>{
 if(profileBusy)return;const file=$('profile-file').files[0];
 if(!file||!file.size||file.size>64*1048576){$('message').textContent=profileWords.choose;return;}
 profileBusy=true;renderProfiles();
 try{
  await api('/api/v1/profiles/import',{method:'POST',headers:{'Upload-Length':String(file.size)}});
  for(let offset=0;offset<file.size;){
   const part=file.slice(offset,Math.min(file.size,offset+262144));
   await api('/api/v1/profiles/import',{method:'PATCH',headers:{'Upload-Offset':String(offset),'Content-Type':'application/octet-stream'},body:part});
   offset+=part.size;profileState={phase:'receiving',received:offset,total:file.size};renderProfiles();
  }
 }catch{ $('message').textContent=profileWords.failed; }
 finally{profileBusy=false;await refreshProfiles();renderProfiles();}
});
$('profile-file').addEventListener('change',()=>{$('profile-picked').textContent=$('profile-file').files[0]?.name||'';renderProfiles();});
$('profile-cancel').addEventListener('click',async()=>{
 if(profileBusy)return;
 try{await api('/api/v1/profiles/import',{method:'DELETE'});}catch{ $('message').textContent=profileWords.failed; }
 await refreshProfiles();
});
function openPs2Kind(kind){
 systemPane='ps2';$('ps2-import-kind').value=kind;$('ps2-import-file').accept=ps2Accept[kind]||'';$('ps2-import-file').value='';$('ps2-picked').textContent='';
 clearPs2Notice();render();$('ps2-import').scrollIntoView?.({block:'start',behavior:'smooth'});
}
// Sistema's checklist: what each emulator still needs, each with the way to send it from here.
function renderChecklist(){
 const box=$('system-check');box.hidden=!session;if(box.hidden)return;
 $('check-title').textContent=say3('What each emulator needs','O que cada emulador precisa','Lo que necesita cada emulador');
 $('check-intro').textContent=say3('Green is ready. Send what is missing from here, or from a USB drive on the console.','Verde está pronto. Envie daqui o que falta, ou pelo pendrive no console.','Verde está listo. Envía desde aquí lo que falta, o con un USB en la consola.');
 const rows=[],sw=state.switch_setup||{},ps2=state.ps2_setup||{},classic=state.classic_setup||{},ps2On=!$('cat-ps2').hidden;
 if(state.system_supported&&sw.known)rows.push(['Nintendo Switch','',[[say3('Keys','Chaves','Claves'),!!sw.keys,()=>openSystem('keys')],['Firmware',!!sw.firmware,()=>openSystem('firmware')]]]);
 if(ps2.known&&ps2On)rows.push(['PlayStation 2','',[['BIOS',!!ps2.active_bios,()=>openPs2Kind('ps2bios')]]]);
 if(classic.known&&ps2On)rows.push(['PlayStation','scph5501.bin · scph5500.bin · scph5502.bin',[['BIOS',!!classic.psx_bios,()=>openPs2Kind('psxbios')]]]);
 if(classic.known&&ps2On)rows.push(['Sega Saturn','mpr-17933.bin · sega_101.bin',[['BIOS',!!classic.saturn_bios,()=>openPs2Kind('psxbios')]]]);
 if(classic.known&&ps2On)rows.push(['PC Engine CD','syscard3.pce · '+say3('only for CD games','só para os jogos em CD','solo para los juegos en CD'),[['System Card',!!classic.pcecd_bios,()=>openPs2Kind('psxbios')]]]);
 rows.push([say3('Other consoles','Outros consoles','Otras consolas'),'Xbox 360 · NES · SNES · Mega Drive · Master System · Game Gear · Game Boy · GBA · Dreamcast · PSP · GameCube · Wii · PC Engine · Nintendo DS',
  [[say3('Nothing else needed','Não precisa de arquivos','No necesita archivos'),true,null]]]);
 $('check-list').replaceChildren(...rows.map(([name,note,items])=>{
  const li=node('li','check-row'),head=node('div','check-name'),list=node('div','check-items');
  head.append(node('b','',name));if(note)head.append(node('small','',note));
  for(const [label,ok,go] of items){
   list.append(node('span','state '+(ok?'ok':'missing'),label+' · '+(ok?say3('ready','pronto','listo'):say3('missing','falta','falta'))));
   if(!ok&&go){const b=node('button','',say3('Send','Enviar','Enviar'));b.type='button';b.addEventListener('click',go);list.append(b);}
  }
  li.append(head,list);return li;
 }));
}
// RetroAchievements: the player's own account, for the classic consoles' achievements. The password
// goes once to the console, which passes it to RetroAchievements and keeps only the token.
let raBusy=false;
function renderRa(){
 const ra=state.retroachievements||{},card=$('ra-card');card.hidden=!session||!ra.available;if(card.hidden)return;
 $('ra-intro').textContent=ra.user?say3('The classic consoles\' achievements go to your RetroAchievements profile. Your password is not kept.','As conquistas dos consoles clássicos vão para o seu perfil do RetroAchievements. A senha não fica guardada.','Los logros de las consolas clásicas van a tu perfil de RetroAchievements. La contraseña no se guarda.'):
  say3('Optional: sign in with a free account from retroachievements.org to unlock achievements in NES, SNES, Mega Drive, Game Boy, PlayStation and the other classic consoles. Only the console keeps the sign-in, never the password.','Opcional: entre com uma conta grátis do retroachievements.org para desbloquear conquistas no NES, SNES, Mega Drive, Game Boy, PlayStation e nos outros consoles clássicos. O console guarda só o acesso, nunca a senha.','Opcional: entra con una cuenta gratuita de retroachievements.org para desbloquear logros en NES, SNES, Mega Drive, Game Boy, PlayStation y las demás consolas clásicas. La consola guarda solo el acceso, nunca la contraseña.');
 const st=$('ra-state');st.hidden=false;st.className='state '+(ra.user?'ok':'');st.textContent=ra.user?say3('Signed in as ','Conectado como ','Conectado como ')+ra.user:say3('Not signed in','Sem conta','Sin cuenta');
 $('ra-form').hidden=!!ra.user;$('ra-signed').hidden=!ra.user;
 $('ra-user-label').textContent=say3('User name','Usuário','Usuario');$('ra-pass-label').textContent=say3('Password','Senha','Contraseña');
 $('ra-in').textContent=raBusy?say3('Signing in…','Entrando…','Entrando…'):say3('Sign in','Entrar','Entrar');$('ra-in').disabled=raBusy;
 $('ra-out').textContent=say3('Sign out','Sair da conta','Cerrar sesión');$('ra-out').disabled=raBusy;
 $('ra-hardcore').checked=!!ra.hardcore;$('ra-hardcore').disabled=raBusy;
 $('ra-hardcore-label').textContent=say3('Hardcore: leaderboards count, with no save states loaded, no rewind and no cheats (from the next game)','Hardcore: placares valem, sem carregar estado, voltar no tempo ou códigos (a partir do próximo jogo)','Hardcore: cuentan las clasificaciones, sin cargar estados, rebobinar ni trucos (desde el próximo juego)');
}
$('ra-form').addEventListener('submit',async event=>{
 event.preventDefault();if(raBusy)return;
 const user=$('ra-user').value.trim(),password=$('ra-pass').value;if(!user||!password)return;
 raBusy=true;$('ra-note').textContent='';renderRa();
 try{
  await api('/api/v1/retroachievements',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({user,password})});
  $('ra-note').textContent=say3('Signed in. Achievements count from the next game you open.','Pronto. As conquistas valem a partir do próximo jogo que você abrir.','Listo. Los logros cuentan desde el próximo juego que abras.');
 }catch(e){
  $('ra-note').textContent=e.message==='refused'?say3('RetroAchievements refused the name or password.','O RetroAchievements recusou o usuário ou a senha.','RetroAchievements rechazó el usuario o la contraseña.'):
   e.message==='network'?say3('The console could not reach RetroAchievements. Check its connection.','O console não conseguiu falar com o RetroAchievements. Veja a conexão dele.','La consola no pudo contactar con RetroAchievements. Revisa su conexión.'):
   say3('Could not sign in. Try again.','Não deu para entrar. Tente de novo.','No se pudo entrar. Inténtalo de nuevo.');
 }finally{$('ra-pass').value='';raBusy=false;await refresh().catch(()=>{});renderRa();}
});
$('ra-hardcore').addEventListener('change',async()=>{
 if(raBusy)return;raBusy=true;renderRa();
 try{await api('/api/v1/retroachievements/hardcore',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({on:$('ra-hardcore').checked})});$('ra-note').textContent='';}
 catch{$('ra-note').textContent=say3('Could not change it. Try again.','Não deu para mudar. Tente de novo.','No se pudo cambiar. Inténtalo de nuevo.');}
 finally{raBusy=false;await refresh().catch(()=>{});renderRa();}
});
$('ra-out').addEventListener('click',async()=>{
 if(raBusy)return;raBusy=true;renderRa();
 try{await api('/api/v1/retroachievements',{method:'DELETE'});$('ra-note').textContent=say3('Signed out. The console no longer sends achievements.','Você saiu. O console não envia mais conquistas.','Sesión cerrada. La consola ya no envía logros.');}
 catch{$('ra-note').textContent=say3('Could not sign out. Try again.','Não deu para sair. Tente de novo.','No se pudo cerrar sesión. Inténtalo de nuevo.');}
 finally{raBusy=false;await refresh().catch(()=>{});renderRa();}
});
function render(){
 renderChecklist();
 renderRa();
 renderProfiles();if(!$('view-profiles').hidden&&!profileBusy)refreshProfiles();
 const ps2=state.ps2_setup||{};
 $('ps2-bios-status').textContent=ps2.known?(ps2.active_bios?(pt?'BIOS ativa: ':es?'BIOS activa: ':'Active BIOS: ')+ps2.active_bios:(pt?'Nenhuma BIOS ativa':es?'Ninguna BIOS activa':'No active BIOS')):'';
 $('ps2-cards-status').textContent=ps2.known?(pt?'Memory cards: ':es?'Tarjetas de memoria: ':'Memory cards: ')+ps2.cards:'';
 $('ps2-wizard-import').disabled=$('ps2-wizard-export').disabled=$('ps2-cards-list').disabled=!state.ps2_card_export||!!state.ps2_card_export_busy||running||contentRunning||systemRunning||!!state.system?.busy||!!state.transfer?.busy||ps2ExportBusy;
 $('ps2-import-kind').disabled=running||contentRunning||systemRunning||!!state.content?.busy;
 const ps2Transfer=state.content||{}, ps2Own=(["ps2bios","ps2card","ps2hdd","ps2usb"].includes(ps2Transfer.tag)||ps2Transfer.tag?.startsWith("ps2edit:"));
 const ps2Available=!!session&&!!state.uploads&&!!state.ps2_card_export;
 $('cat-ps2').hidden=!ps2Available;
 
 $('ps2-import-send').disabled=running||contentRunning||systemRunning||state.system?.busy||state.transfer?.busy||!ps2Transfer.available||(ps2Transfer.id&&ps2Transfer.phase!=='complete'&&ps2Transfer.tag!==$('ps2-import-kind').value);
 const ps2Pending=ps2Own&&!!ps2Transfer.id&&ps2Transfer.phase!=='complete';
 $('ps2-import-pause').hidden=$('ps2-import-discard').hidden=!ps2Pending;
 $('ps2-import-pause').disabled=$('ps2-import-discard').disabled=!ps2Pending||['validating','publishing'].includes(ps2Transfer.phase);
 $('ps2-import-rate').hidden=$('ps2-import-eta').hidden=!contentRunning;
 if(session&&!state.library&&pane==='library')pane='games';
 if(session&&((['keys','firmware'].includes(systemPane)&&!state.system_supported)||(systemPane==='amiibo'&&!state.amiibo)||(systemPane==='ps2'&&!ps2Available)||(systemPane==='profile'&&!state.profiles)))
  systemPane=state.system_supported?'keys':state.amiibo?'amiibo':ps2Available?'ps2':'logs';
 if(session&&switchPane!=='amiibo'&&!state.system_supported)switchPane='amiibo';
 $('ps2-import').hidden=!ps2Available||systemPane!=='ps2';
 renderLogs();
 renderUpdate();
 const s=state.transfer||{};
 $('upload').hidden=!session||!state.uploads||pane!=='games';
 const pending=!!s.id&&s.phase!=='complete';
 if(pending)where=s.destination==='developer'?'developer':'internal';else if(!s.developer_available)where='internal';
 $('where').hidden=!s.developer_available&&where!=='developer';
 for(const id of ['internal','developer']){const b=$('where-'+id);b.setAttribute('aria-selected',String(where===id));b.disabled=running||pending;}
 // Both volumes: the internal one and, when present, Dev Mode's storage on D:.
 const gib=bytes=>{const gb=(bytes||0)/1e9;return (gb>=100?Math.floor(gb):gb.toFixed(1))+' GB';};
 $('space').textContent=words.free+': '+(s.developer_available?'\n'+words['where-internal']+' · '+gib(s.free_bytes)+'\n'+words['where-developer']+' · '+gib(s.developer_free_bytes):gib(s.free_bytes));
 const transfer=running&&gameProgress?gameProgress:s.phase==='complete'?{}:s;
 $('job').textContent=(transfer.name?transfer.name+'\n':'')+(words[transfer.phase]||words.idle);
 $('progress').value=transfer.length?Math.min(1,(transfer.received||0)/transfer.length):0;
 $('percent').textContent=percent(transfer.received||0,transfer.length);
 $('confirmed').textContent=words.confirmed+': '+mib(transfer.offset||0)+' / '+mib(transfer.length||0)+' MiB';
 $('files').disabled=running;$('name').disabled=running||s.phase==='validating'||s.phase==='publishing';
 $('send').disabled=running||contentRunning||systemRunning||dumpRunning||state.dump?.busy||state.content?.busy||state.system?.busy||!session||!state.uploads||s.phase==='ready'||s.phase==='validating'||s.phase==='publishing';
 $('pause').disabled=systemRunning||state.system?.busy||!s.id||s.phase==='complete'||s.phase==='validating'||s.phase==='publishing';
 $('discard').disabled=systemRunning||state.system?.busy||!s.id||s.phase==='complete'||s.phase==='validating'||s.phase==='publishing';
 $('rename').disabled=running||systemRunning||state.system?.busy||!s.id||s.phase==='complete'||s.phase==='validating'||s.phase==='publishing';
 $('name-field').hidden=!pending&&$('files').files.length!==1;
 $('pause').hidden=$('discard').hidden=$('rename').hidden=!pending;$('upload-panel').hidden=!pending&&!running;
 
 $('upload-back').hidden=!state.library;$('library-add').hidden=true; // The + card adds games.
 renderDump();
 const d=state.dump||{};
 $('library-add').textContent=pending?nav.uploading+' · '+percent(s.received||0,s.length):d.id&&d.phase!=='complete'?nav.uploading+' · '+percent(d.received||0,d.length):nav.add;
 if(!running&&pane==='games'&&!$('view-content').hidden&&s.error&&s.phase!=='complete')$('message').textContent=words[s.error]||words.interrupted;
 renderSystem();
 renderLibrary();
 renderAmiibo();
 renderNextendo();
 renderGuide();
 // A lit button always has something to send.
 for(const [button,inputs]of needsFiles)if(!inputs.some(id=>$(id).files?.length))$(button).disabled=true;
 $('send').textContent=pending?words.resume:words.send;
 $('dump-send').textContent=d.id&&d.phase!=='complete'?dumpWords.resume:dumpWords.send;
}
// This page's version, filled in by the console when it serves it. A tab left open across a
// Arara update keeps running the old page; the console names the page it serves now in the
// status, and the old one hands its session to a reload so nobody types the code again.
const pageVersion='@@PAGE_VERSION@@';
let reloading=false;
function newerPage(){
 if(reloading||!state.page||state.page===pageVersion)return false;
 // Once per version: if the reload still brings an old page, keep working instead of looping.
 try{if(sessionStorage.getItem('jadyx-reloaded')===state.page)return false;
  sessionStorage.setItem('jadyx-reloaded',state.page);
  if(!running&&!contentRunning&&!systemRunning)sessionStorage.setItem('jadyx-session',session);}catch{return false;}
 reloading=true;clearInterval(timer);location.reload();return true;
}
async function refresh(){const response=await api('/api/v1/status');state=await response.json();if(newerPage())return state;render();followLibrary();return state;}
async function connected(token){
 session=token;$('code').value='';$('pair').hidden=true;$('connection').textContent=words.ok;
 await refresh();if(reloading)return;clearInterval(timer);let polling=false;
 openLinked();
 // An upload left unfinished is what the player came back for.
 if(state.uploads&&state.transfer?.id&&state.transfer.phase!=='complete'){
  setGameImportMode(isPs2GameName(state.transfer.name||''));$('name').value=state.transfer.name||'';pane='games';render();
 }else if(state.uploads&&state.dump?.id&&state.dump.phase!=='complete'){
  pane='games';render();
 }else if(state.uploads&&state.ps2_card_export&&state.content?.id&&state.content.phase!=='complete'&&state.content.tag?.startsWith('ps2edit:')){
  systemPane='ps2';choose(tabs,'tab-system');render();
 }else if(state.uploads&&state.ps2_card_export&&state.content?.id&&state.content.phase!=='complete'&&Object.hasOwn(ps2Accept,state.content.tag)){
  $('ps2-import-kind').value=state.content.tag;$('ps2-import-file').accept=ps2Accept[state.content.tag];systemPane='ps2';choose(tabs,'tab-system');render();
 }
 timer=setInterval(async()=>{if(polling)return;polling=true;try{await refresh();failures=0;$('connection').textContent=words.ok;}catch(error){
 // After the package went to Device Portal, the console going away is the install closing Arara.
 if(updateStarted&&(error.message==='lost'||++failures>=3)){clearInterval(timer);session='';updateGone=true;renderUpdate();}
 else if(error.message==='lost'){clearInterval(timer);stopped=true;dumpStopped=true;if(currentXHR)currentXHR.abort();session='';$('pair').hidden=false;$('upload').hidden=true;$('connection').textContent=words.lost;}
 else $('connection').textContent=words.interrupted;
 }finally{polling=false;}},1000);
}
$('pair').addEventListener('submit',async event=>{
 event.preventDefault();$('connect').disabled=true;$('message').textContent='';
 try{
 const response=await fetch('/api/v1/pair',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({code:$('code').value})});
 if(!response.ok){$('connection').textContent=response.status===429?words.attempts:words.bad;return;}
 await connected((await response.json()).session);
 }catch{$('connection').textContent=words.lost;}finally{$('connect').disabled=false;}
});
// The session an older copy of this page handed over before reloading; read once, then gone.
(()=>{let token='';try{token=sessionStorage.getItem('jadyx-session')||'';sessionStorage.removeItem('jadyx-session');}catch{}
 if(token)connected(token).catch(()=>{session='';$('pair').hidden=false;$('connection').textContent=words.lost;});})();
// A link from the console's QR code: #pair=<code> connects this browser at once and #open=<tab>
// then shows that tab. The fragment never reaches the network and leaves the address bar here,
// so the code stays out of the history; it pairs once anyway.
let linkedTab='';
function openLinked(){
 const tab={games:'tab-games',amiibo:'tab-amiibo',nextendo:'tab-nextendo',system:'tab-system'}[linkedTab];linkedTab='';
 if(tab&&!$(tab).hidden&&$(tab).ariaSelected!=='true')$(tab).click();
}
(()=>{if(location.hash.length<2)return;const link=new URLSearchParams(location.hash.slice(1));
 try{history.replaceState(null,'',location.pathname+location.search);}catch{}
 linkedTab=link.get('open')||'';const code=(link.get('pair')||'').replace(/\D/g,'').slice(0,4);
 if(code.length===4&&!session){$('code').value=code;$('pair').requestSubmit?.();}
 else if(session)setTimeout(openLinked,0);})();
// Only digits; the eighth one connects without reaching for the button.
$('code').addEventListener('input',()=>{const code=$('code').value.replace(/\D/g,'').slice(0,4);$('code').value=code;
 if(code.length===4&&!$('connect').disabled)$('pair').requestSubmit?.();});
// SHA-256 fallback is required because WebCrypto is not available on ordinary HTTP LAN origins.
// Only first/last 64 KiB + file identity are sampled: this is a resume fingerprint, not full integrity validation.
function sha256(input){
 const k=[0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2];
 const h=new Uint32Array([0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19]);
 const data=new Uint8Array(Math.ceil((input.length+9)/64)*64);data.set(input);data[input.length]=128;
 const view=new DataView(data.buffer);view.setUint32(data.length-8,Math.floor(input.length/0x20000000));view.setUint32(data.length-4,(input.length*8)>>>0);
 const w=new Uint32Array(64),rotr=(n,r)=>(n>>>r)|(n<<(32-r));
 for(let offset=0;offset<data.length;offset+=64){
 for(let i=0;i<16;i++)w[i]=view.getUint32(offset+4*i);
 for(let i=16;i<64;i++){const a=w[i-15],b=w[i-2];w[i]=(w[i-16]+(rotr(a,7)^rotr(a,18)^(a>>>3))+w[i-7]+(rotr(b,17)^rotr(b,19)^(b>>>10)))>>>0;}
 let [a,b,c,d,e,f,g,j]=h;
 for(let i=0;i<64;i++){const t1=(j+(rotr(e,6)^rotr(e,11)^rotr(e,25))+((e&f)^(~e&g))+k[i]+w[i])>>>0;
 const t2=((rotr(a,2)^rotr(a,13)^rotr(a,22))+((a&b)^(a&c)^(b&c)))>>>0;
 j=g;g=f;f=e;e=(d+t1)>>>0;d=c;c=b;b=a;a=(t1+t2)>>>0;}
 const values=[a,b,c,d,e,f,g,j];for(let i=0;i<8;i++)h[i]=(h[i]+values[i])>>>0;
 }
 return Array.from(h,n=>n.toString(16).padStart(8,'0')).join('');
}
async function fingerprint(file){
 const identity=new TextEncoder().encode(JSON.stringify([file.name,file.size,file.lastModified]));
 const first=new Uint8Array(await file.slice(0,65536).arrayBuffer());
 const last=new Uint8Array(await file.slice(Math.max(0,file.size-65536)).arrayBuffer());
 const bytes=new Uint8Array(identity.length+first.length+last.length);bytes.set(identity);bytes.set(first,identity.length);bytes.set(last,identity.length+first.length);
 return sha256(bytes);
}
const base64=s=>btoa(String.fromCharCode(...new TextEncoder().encode(s)));
function patch(url,offset,blob){return new Promise((resolve,reject)=>{
 const xhr=new XMLHttpRequest();currentXHR=xhr;xhr.open('PATCH',url);
 for(const [key,value]of Object.entries(headers({'Content-Type':'application/offset+octet-stream','Upload-Offset':String(offset)})))xhr.setRequestHeader(key,value);
 xhr.onload=()=>{currentXHR=null;if(xhr.status===204)resolve(Number(xhr.getResponseHeader('Upload-Offset')));else{let error='interrupted';try{error=JSON.parse(xhr.responseText).error||error;}catch{}reject(Error(xhr.status===401?'lost':error));}};
 xhr.onerror=()=>{currentXHR=null;reject(Error('interrupted'));};xhr.onabort=()=>{currentXHR=null;reject(Error('paused'));};xhr.send(blob);
});}
// Games and updates/DLC share this resumable client. A target names the status record, its
// route, the extra metadata (an update/DLC names its kind and game) and where speed is shown.
const gameTarget={key:'transfer',base:'/api/v1/uploads',tag:'',get metadata(){return {destination:where};},rate:'rate',eta:'eta'};
for(const id of ['internal','developer'])$('where-'+id).addEventListener('click',()=>{if(!running){where=id;render();}});
async function sendFile(file,name,target=gameTarget){
 const game=target===gameTarget;
 if(game){gameProgress={name,length:file.size,offset:0,received:0,phase:'receiving'};for(const id of ['rate','eta'])$(id).textContent='';render();}
 const signature=await fingerprint(file);if(stopped)throw Error('paused');
 await refresh();let s=state[target.key];
 if(s.id&&s.phase!=='complete'){
 if(s.fingerprint!==signature||s.length!==file.size||(s.tag||'')!==target.tag)throw Error('same');
 currentId=s.id;
 if(s.name!==name)await api(target.base+'/'+currentId+'/rename',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({name})});
 }else{
 const metadata=Object.entries({filename:name,fingerprint:signature,...target.metadata}).map(([key,value])=>key+' '+base64(value)).join(',');
 const created=await api(target.base,{method:'POST',headers:{'Upload-Length':String(file.size),'Upload-Metadata':metadata}});
 currentId=created.headers.get('Location').split('/').pop();
 }
 const url=target.base+'/'+currentId;
 let offset=Number((await api(url,{method:'HEAD'})).headers.get('Upload-Offset')),attempts=0;
 if(game){gameProgress={...gameProgress,id:currentId,offset,received:offset};render();}
 while(offset<file.size){
 if(stopped)throw Error('paused');
 const start=performance.now(),before=offset,blob=file.slice(offset,Math.min(file.size,offset+chunk));
 try{
 offset=await patch(url,offset,blob);
 if(!Number.isSafeInteger(offset)||offset<=before||offset>file.size)throw Error('offset');
 const elapsed=Math.max(.001,(performance.now()-start)/1000);rates.push({bytes:offset-before,time:elapsed});if(rates.length>8)rates.shift();
 const speed=rates.reduce((a,x)=>a+x.bytes,0)/rates.reduce((a,x)=>a+x.time,0);
 $(target.rate).textContent=words.speed+': '+mib(speed)+' MiB/s';$(target.eta).textContent=words.eta+': '+formatDuration((file.size-offset)/speed);attempts=0;
 if(game){gameProgress={...gameProgress,offset,received:offset};render();}
 }catch(error){
 if(stopped||error.message==='paused'||error.message==='lost'||!['interrupted','offset'].includes(error.message)||attempts++>=5)throw error;
 await delay(Math.min(3000,250*2**attempts));if(stopped)throw Error('paused');
 offset=Number((await api(url,{method:'HEAD'})).headers.get('Upload-Offset'));
 }
 }
 if(stopped)throw Error('paused');
 if(game){gameProgress={...gameProgress,phase:'validating'};render();}
 await api(url+'/finish',{method:'POST'});
 for(;;){await delay(500);await refresh();s=state[target.key];if(stopped)throw Error('paused');if(s.id!==currentId)continue;if(s.error)throw Error(s.error);if(s.phase==='complete')return;if(s.phase==='paused')throw Error('paused');}
}
// Xbox 360: what a package or a save can be refused for, and the words of its game's page.
const x360Words=pt?{
 tab:'Atualizações e DLC',pick:'Selecionar atualização ou DLC',drop:'ou arraste os arquivos para cá; o console confere de qual jogo são',none:'Nenhuma atualização ou DLC instalada.',update:'Atualização',dlc:'DLC',
 intro:'Baixe os saves deste jogo no perfil atual, ou carregue os de outro console.',
 pc:'No Xenia do PC: entre em content, abra a pasta do seu perfil e comprima a pasta do jogo inteira (a que contém 00000001 e Headers).',save_inside:'✔ A pasta do jogo inteira, ou o que há dentro dela',
 external:'Este jogo está em uma pasta externa ou junto de outros arquivos; o Arara não apaga nada de lá.',
 x360_package:'Esse arquivo não é um pacote de Xbox 360, ou está danificado.',x360_is_game:'Esse pacote é um jogo, não uma atualização ou DLC. Envie em Adicionar jogos.',x360_kind:'Esse pacote não é atualização nem DLC.',x360_other:'Esse pacote é de outro jogo: ',
 x360_incomplete:'O pacote está incompleto. Copie-o de novo.',x360_split:'Esse DLC vem com uma pasta .data ao lado. Copie os dois para um pendrive e instale pelo console, em Atualizações e DLC.',x360_title:'Não foi possível identificar o jogo. Se ele está no pendrive, conecte-o ao console.',
 x360_save:'Isso não é um save de Xbox 360: falta a pasta 00000001.',x360_save_other:'Esse save é de outro jogo.',
 x360_is_content:'Esse pacote é uma atualização, DLC ou save. Abra o jogo na biblioteca e envie por lá.',x360_folder:'Esse jogo é dividido: use Enviar pasta, abaixo, e selecione a pasta que contém o arquivo e a pasta .data.'
}:es?{
 tab:'Actualizaciones y DLC',pick:'Seleccionar actualización o DLC',drop:'o suelta los archivos aquí; la consola comprueba de qué juego son',none:'No hay actualizaciones ni DLC.',update:'Actualización',dlc:'DLC',
 intro:'Descarga las partidas de este juego en el perfil actual, o carga las de otra consola.',
 pc:'En Xenia para PC: entra en content, abre la carpeta de tu perfil y comprime la carpeta del juego entera (la que contiene 00000001 y Headers).',save_inside:'✔ La carpeta del juego entera, o lo que hay dentro',
 external:'Este juego está en una carpeta externa o junto a otros archivos; Arara no borra nada de ahí.',
 x360_package:'Ese archivo no es un paquete de Xbox 360, o está dañado.',x360_is_game:'Ese paquete es un juego, no una actualización ni un DLC. Súbelo en Añadir juegos.',x360_kind:'Ese paquete no es una actualización ni un DLC.',x360_other:'Ese paquete es de otro juego: ',
 x360_incomplete:'El paquete está incompleto. Cópialo de nuevo.',x360_split:'Ese DLC viene con una carpeta .data al lado. Copia los dos a una memoria USB e instálalo desde la consola, en Actualizaciones y DLC.',x360_title:'No se pudo identificar el juego. Si está en una memoria USB, conéctala a la consola.',
 x360_save:'Eso no es una partida de Xbox 360: falta la carpeta 00000001.',x360_save_other:'Esa partida es de otro juego.',
 x360_is_content:'Ese paquete es una actualización, un DLC o una partida. Abre el juego en la biblioteca y súbelo desde ahí.',x360_folder:'Ese juego está dividido: usa Enviar carpeta, abajo, y elige la carpeta que contiene el archivo y la carpeta .data.'
}:{
 tab:'Updates and DLC',pick:'Choose an update or DLC',drop:'or drop the files here; the console checks which game they are for',none:'No updates or DLC installed.',update:'Update',dlc:'DLC',
 intro:'Download this game\'s saves on the current profile, or load the ones from another console.',
 pc:'On Xenia for PC: go to content, open your profile\'s folder and compress the whole game folder (the one with 00000001 and Headers).',save_inside:'✔ The whole game folder, or what is inside it',
 external:'This game is in an external folder or next to other files; Arara deletes nothing there.',
 x360_package:'That file is not an Xbox 360 package, or it is damaged.',x360_is_game:'That package is a game, not an update or DLC. Upload it in Add games.',x360_kind:'That package is neither an update nor DLC.',x360_other:'That package is for another game: ',
 x360_incomplete:'The package is incomplete. Copy it again.',x360_split:'That DLC comes with a .data folder beside it. Copy both to a USB drive and install it on the console, in Updates and DLC.',x360_title:'The game could not be identified. If it is on a USB drive, connect it to the console.',
 x360_save:'That is not an Xbox 360 save: the 00000001 folder is missing.',x360_save_other:'That save is for another game.',
 x360_is_content:'That package is an update, DLC or save. Open the game in the library and upload it there.',x360_folder:'That game is split: use Send folder, below, and choose the folder that has the file and its .data folder.'
};
const isoUnassigned=name=>/\.iso$/i.test(name)&&!/\.(ps2|x360|psp|gc|wii)\.iso$/i.test(name),chdUnassigned=name=>/\.chd$/i.test(name)&&!/\.(ps1|psx|dc|saturn|pcecd)\.chd$/i.test(name),isoTags=['ps2','x360','psp','gc','wii'],chdTags=['ps1','dc','saturn','pcecd'],isoTag=name=>name.match(/\.(ps2|x360|psp|gc|wii)\.iso$/i)?.[1].toLowerCase(),chdTag=name=>name.match(/\.(ps1|psx|dc|saturn|pcecd)\.chd$/i)?.[1].toLowerCase().replace('psx','ps1');
const isoField=$('iso-platform-field'),isoPlatform=$('iso-platform');
$('iso-platform-label').textContent=pt?'De qual console é este jogo?':es?'¿De qué consola es este juego?':'Which console is this game for?';
$('iso-platform-empty').textContent=pt?'Selecione a plataforma':es?'Selecciona la plataforma':'Choose platform';
const isPs2GameName=name=>/(?:\.chd|\.ps2\.iso)$/i.test(name);
let ps2GameMode=false;
const allGameTypes=''; // An Xbox 360 package has no extension: a filter here would hide it.
const allFormats=pt?'Switch: NSP, NSZ, XCI, XCZ, NCA, NRO · PS2: CHD ou ISO · Xbox 360: ISO, XEX ou pacote (Arcade e GOD) · Clássicos: NES, SNES, Master System, Game Gear, Mega Drive, Game Boy, GBC, GBA · PlayStation: BIN, PBP, CHD · Dreamcast: CDI, CHD · CUE, GDI ou M3U com as faixas: em Jogos em pasta · PSP: CSO, ISO · GameCube e Wii: RVZ, ISO, GCZ, WBFS, WIA · PC Engine: PCE, SGX · Saturn e PC Engine CD: CUE ou CHD numa pasta saturn ou pcecd · Nintendo DS: NDS · Nintendo 64: Z64, N64, V64':es?'Switch: NSP, NSZ, XCI, XCZ, NCA, NRO · PS2: CHD o ISO · Xbox 360: ISO, XEX o paquete (Arcade y GOD) · Clásicos: NES, SNES, Master System, Game Gear, Mega Drive, Game Boy, GBC, GBA · PlayStation: BIN, PBP, CHD · Dreamcast: CDI, CHD · CUE, GDI o M3U con sus pistas: en Juegos en carpeta · PSP: CSO, ISO · GameCube y Wii: RVZ, ISO, GCZ, WBFS, WIA · PC Engine: PCE, SGX · Saturn y PC Engine CD: CUE o CHD en una carpeta saturn o pcecd · Nintendo DS: NDS · Nintendo 64: Z64, N64, V64':'Switch: NSP, NSZ, XCI, XCZ, NCA, NRO · PS2: CHD or ISO · Xbox 360: ISO, XEX or package (Arcade and GOD) · Classics: NES, SNES, Master System, Game Gear, Mega Drive, Game Boy, GBC, GBA · PlayStation: BIN, PBP, CHD · Dreamcast: CDI, CHD · CUE, GDI or M3U with its tracks: under Games in a folder · PSP: CSO, ISO · GameCube and Wii: RVZ, ISO, GCZ, WBFS, WIA · PC Engine: PCE, SGX · Saturn and PC Engine CD: CUE or CHD in a saturn or pcecd folder · Nintendo DS: NDS · Nintendo 64: Z64, N64, V64';
const x360GameTypes=[0x7000,0x4000,0xD0000,0x80000];
/// What an Xbox 360 package says of itself, or nothing when the file is not one.
async function x360Package(file){
 if(file.size<0x1000)return null;
 const b=new Uint8Array(await file.slice(0,0x500).arrayBuffer());if(b.length<0x500||!['LIVE','PIRS','CON '].includes(String.fromCharCode(...b.subarray(0,4))))return null;
 const v=new DataView(b.buffer,b.byteOffset),type=v.getUint32(0x344);let name='';
 for(let at=0x411;at<0x4F0;at+=2){const c=v.getUint16(at);if(!c)break;name+=String.fromCharCode(c);}
 return {game:x360GameTypes.includes(type),dataFiles:v.getUint32(0x39D),name:name.replace(/[<>:"\/|?*\x00-\x1f]/g,' ').replace(/\s+/g,' ').trim().replace(/[. ]+$/,'')};
}
/// The name a file goes by on the console: a package takes its game's, or the one the player typed.
async function x360GameName(file,name){
 if(/\.(nsp|xci|nro|nsz|xcz|nca|chd|xex|iso)$/i.test(file.name))return name;
 const found=await x360Package(file);if(!found)return name;
 if(!found.game)throw Error('x360_is_content');if(found.dataFiles)throw Error('x360_folder');
 return (name===file.name?found.name||name:name).replace(/\.x360$/i,'')+'.x360';
}
function setGameImportMode(ps2){
 ps2GameMode=ps2;
 $('files').accept=ps2?'.chd,.iso':allGameTypes;
 $('uploadtitle').textContent=ps2?(pt?'Adicionar jogos de PS2':es?'Añadir juegos de PS2':'Add PS2 games'):words.uploadtitle||'Add games';
 $('fileslabel').textContent=ps2?(pt?'Selecionar jogos CHD ou ISO':es?'Seleccionar juegos CHD o ISO':'Choose CHD or ISO games'):(pt?'Selecionar jogos':es?'Seleccionar juegos':'Choose games');
 // One line for PS2 alone; every console's formats folded away under the box, a line each.
 $('game-formats').textContent=ps2?'PlayStation 2 · CHD / ISO':'';$('game-formats').hidden=!ps2;
 $('formats-list').hidden=ps2;$('formats-summary').textContent=pt?'Formatos aceitos, por console':es?'Formatos aceptados, por consola':'Accepted formats, by console';
 $('formats-items').replaceChildren(...allFormats.split(' · ').map(line=>{const at=line.indexOf(': '),li=node('li');li.append(node('b','',line.slice(0,at)),' '+line.slice(at+2));return li;}));
 isoPlatform.value=ps2?'ps2':'';isoField.hidden=true;
}
function pendingGamePlatform(){const s=state.transfer||{};return s.id&&s.phase!=='complete'?isoTag(s.name||'')||chdTag(s.name||'')||'':'';}
setGameImportMode(false);
function isoDestination(name,platform){
 if(!isoUnassigned(name))return name;
 if(!isoTags.includes(platform))throw Error('iso_platform');
 return name.replace(/\.iso$/i,'.'+platform+'.iso');
}
function gameDestination(original,name,platform,ps2Only=false){
 // A .bin is a PlayStation disc, the only one that comes as a raw image: "<game>.ps1.bin" on the console.
 if(!ps2Only&&/\.bin$/i.test(original)){
  if(!/\.bin$/i.test(name))throw Error('iso_platform');
  return name.replace(/(?:\.(?:ps1|psx))?\.bin$/i,'.ps1.bin');
 }
 if(ps2Only&&(!/\.(chd|iso)$/i.test(original)||/\.(x360|psp|gc|wii)\.iso$/i.test(original)||chdTag(original)))throw Error('ps2_game_format');
 if(!ps2Only&&/\.chd$/i.test(original)&&/\.chd$/i.test(name)){
  // PlayStation 2 by default; PlayStation, Dreamcast, Saturn or PC Engine CD when the name or the platform field says so.
  const source=chdTag(original),dest=chdTag(name),picked=chdTags.includes(platform)?platform:'';
  if(platform&&platform!=='ps2'&&!picked)throw Error('iso_platform');
  const chosen=source||picked||dest||'';
  if((source&&source!==chosen)||(dest&&dest!==chosen)||(picked&&picked!==chosen)||(platform==='ps2'&&(source||dest)))throw Error('iso_platform');
  const base=name.replace(/\.(ps1|psx|dc|saturn|pcecd)\.chd$/i,'.chd');
  return chosen?base.replace(/\.chd$/i,'.'+chosen+'.chd'):base;
 }
 if(!/\.iso$/i.test(original)){
  if(ps2Only&&!/\.chd$/i.test(name))throw Error('ps2_game_format');
  return name;
 }
 if(!/\.iso$/i.test(name))throw Error('iso_platform');
 if(chdTags.includes(platform))throw Error('iso_platform');
 const source=isoTag(original);
 const dest=isoTag(name);
 const chosen=ps2Only?'ps2':source||platform||dest;
 if((source&&source!==chosen)||(dest&&dest!==chosen))throw Error('iso_platform');
 return isoDestination(name,chosen);
}
$('files').addEventListener('change',()=>{
 const files=Array.from($('files').files);
 if(files.length)$('name').value=files[0].name;
 isoPlatform.value=ps2GameMode?'ps2':pendingGamePlatform()||(files.some(file=>isoUnassigned(file.name))?'':files.some(file=>chdUnassigned(file.name))?'ps2':'');isoField.hidden=ps2GameMode||!files.some(file=>isoUnassigned(file.name)||chdUnassigned(file.name));renderConsoleChips();
 picked('files-picked','files');if(!running){queueItems=[];renderQueue();}render();
});
// The file inputs cover their drop zones, so a drop lands on the input itself; this only lights the zone.
for(const id of ['files','content-files','keys-files','firmware-files']){
 for(const event of ['dragenter','dragover'])$(id).addEventListener(event,e=>e.target.parentElement.classList.add('over'));
 for(const event of ['dragleave','drop'])$(id).addEventListener(event,e=>e.target.parentElement.classList.remove('over'));
}
$('send').addEventListener('click',async()=>{
 if(running||contentRunning||systemRunning||state.system?.busy||state.content?.busy)return;const files=Array.from($('files').files);if(!files.length){$('message').textContent=words.choose;return;}
 running=true;stopped=false;rates=[];clearPs2Notice();$('message').textContent='';gameProgress={name:files[0].name,length:files[0].size,offset:0,received:0,phase:'receiving'};render();
 try{
 const platform=ps2GameMode?'ps2':isoPlatform.value;
 const names=files.map(file=>gameDestination(file.name,files.length===1?$('name').value:file.name,platform,ps2GameMode));
 if(!ps2GameMode)for(let i=0;i<files.length;i++)names[i]=await x360GameName(files[i],names[i]);
 const pending=pendingGamePlatform();
 if(pending&&names.length&&isoTag(names[0])!==pending&&chdTag(names[0])!==pending)throw Error('iso_platform');
 queueItems=names.map(name=>({name,state:'waiting'}));renderQueue();
 for(let i=0;i<files.length;i++){if(stopped)break;$('queue').textContent=words.queue+': '+(files.length-i-1);
  queueItems[i].state='sending';renderQueue();
  try{await sendFile(files[i],names[i]);}catch(error){queueItems[i].state='failed';renderQueue();throw error;}
  queueItems[i].state=stopped?'stopped':'done';renderQueue();}
 if(stopped){for(const item of queueItems)if(item.state==='waiting')item.state='stopped';renderQueue();}
 if(!stopped){$('files').value='';$('name').value='';isoPlatform.value=ps2GameMode?'ps2':'';isoField.hidden=true;$('message').textContent=words.complete;}
 }
 catch(error){$('message').textContent=error.message==='ps2_game_format'?(pt?'Selecione jogos PS2 em CHD ou ISO.':es?'Selecciona juegos PS2 en CHD o ISO.':'Choose PS2 CHD or ISO games.'):error.message==='iso_platform'?(pt?'Escolha a plataforma dos discos (ISO ou CHD). Envie plataformas diferentes em grupos separados.':es?'Elige la plataforma de los discos (ISO o CHD). Envía plataformas distintas por separado.':'Choose the platform for the discs (ISO or CHD). Upload different platforms in separate groups.'):x360Words[error.message]||reason(error);}finally{running=false;gameProgress=null;currentXHR=null;for(const id of ['rate','eta','queue'])$(id).textContent='';try{await refresh();}catch{}render();}
});
// Several games at once: each file's line says where it is (waiting, sending, on the console).
let queueItems=[];
function renderQueue(){
 const list=$('queue-list');if(!list)return;list.hidden=queueItems.length<2;
 const said={waiting:say3('Waiting','Na fila','En cola'),sending:say3('Sending…','Enviando…','Enviando…'),done:say3('On the console','No console','En la consola'),
  failed:say3('Did not go','Não foi','No se envió'),stopped:say3('Paused','Pausado','En pausa')};
 list.replaceChildren(...queueItems.map(item=>{const row=node('li','q-'+item.state),text=node('span');
  text.append(node('b','',item.name),node('small','',said[item.state]));row.append(text);return row;}));
}
async function control(action,target=gameTarget){
 stopped=true;if(currentXHR)currentXHR.abort();$('message').textContent='';
 try{await refresh();const id=state[target.key]?.id;if(!id)return;
 for(let retry=0;;retry++)try{await api(target.base+'/'+id+(action==='pause'?'/pause':''),{method:action==='pause'?'POST':'DELETE'});break;}
 catch(error){if(error.message!=='busy'||retry>=15)throw error;await delay(100);}
 await refresh();}catch(error){$('message').textContent=reason(error);}
}
$('pause').addEventListener('click',()=>control('pause'));$('discard').addEventListener('click',()=>control('discard'));
$('rename').addEventListener('click',async()=>{try{await api('/api/v1/uploads/'+state.transfer.id+'/rename',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({name:gameDestination(state.transfer.name,$('name').value,pendingGamePlatform(),false)})});$('message').textContent='';await refresh();}catch(error){$('message').textContent=error.message==='iso_platform'?(pt?'Mantenha a plataforma e a extensão do disco.':es?'Conserva la plataforma y la extensión del disco.':'Keep the disc platform and extension.'):reason(error);}});

// God of War III is a folder. The console names the file and the offset it wants next, so a page
// opened again with the same folder continues where the last one stopped.
const dumpWords=pt?{
 title:'Jogos em pasta',hint:'God of War III Remastered: a pasta do jogo extraído e descriptografado, com eboot.bin, sce_sys e sce_module (PKG não é aceito). Xbox 360 (GOD): a pasta que contém o arquivo do jogo e a pasta .data dele. PlayStation, Saturn, PC Engine CD e Dreamcast: a pasta com o CUE, GDI ou M3U e as faixas.',console:'Console do disco',dump_disc:'O CUE, GDI ou M3U cita um arquivo que não está nessa pasta. Confira os nomes e envie a pasta inteira.',pick:'Selecionar pasta do jogo',send:'Enviar pasta',resume:'Retomar envio',pause:'Pausar',discard:'Descartar envio',
 receiving:'Enviando',paused:'Pausado. Selecione a mesma pasta para continuar.',ready:'Aguardando o console',validating:'Conferindo os arquivos',files:'arquivos',done:'O jogo está na biblioteca do Arara.',dump_package:'Esses arquivos não formam um jogo de Xbox 360 completo.',dump_exists:'Esse jogo já está no console. Apague-o da biblioteca antes de enviar de novo.',
 dump_files:'Essa pasta não é um jogo completo: faltam eboot.bin, sce_sys/param.sfo ou os módulos de sce_module.',dump_multiple:'Há mais de um jogo nessa pasta. Selecione a pasta de um só.',dump_path:'Há um arquivo com nome que o console não aceita.',dump_limit:'A pasta tem arquivos demais.',
 dump_title:'Esse não é o God of War III Remastered (CUSA01623, CUSA01715 ou CUSA01720).',dump_encrypted:'O eboot.bin está criptografado. É preciso um dump descriptografado do seu jogo.',dump_damaged:'Um arquivo chegou incompleto ao disco. Descarte e envie de novo.',dump_other:'Há um envio pendente de outra pasta. Continue com ela ou descarte.',
 exists:'O God of War III já está neste armazenamento. Apague-o da biblioteca antes de enviar de novo.',
 remove_ps2:'Apaga só o arquivo do jogo. Os memory cards e os saves ficam. Não pode ser desfeito.',remove_classic:'Apaga só os arquivos do jogo. Os saves e os estados salvos ficam no console. Não pode ser desfeito.',classic_tracks:'As faixas deste jogo dividem a pasta com outros arquivos; apague-o pelo gerenciador de arquivos do Arara.',remove_native:'Apaga só os arquivos do jogo. Seus saves ficam no console. Não pode ser desfeito.',remove_x360:'Apaga só o jogo. Atualizações, DLC, saves e conquistas ficam guardados. Não pode ser desfeito.',
 saves:'Saves',none:'Nenhum save gravado ainda.',loading:'Lendo os saves…',failed:'Não foi possível ler os saves.',note:'Só aparecem saves concluídos. Baixe uma cópia em ZIP para guardar.',download:'Baixar',
 dump_root:'O jogo está solto na pasta de jogos; mova-o para uma subpasta para poder apagá-lo.',dump_shared:'Há outros jogos dentro da pasta do God of War III; nada foi apagado.',refused:'O console recusou o envio.'
}:es?{
 title:'Juegos en carpeta',hint:'God of War III Remastered: la carpeta del juego extraído y descifrado, con eboot.bin, sce_sys y sce_module (no se admite PKG). Xbox 360 (GOD): la carpeta que contiene el archivo del juego y su carpeta .data. PlayStation, Saturn, PC Engine CD y Dreamcast: la carpeta con el CUE, GDI o M3U y sus pistas.',console:'Consola del disco',dump_disc:'El CUE, GDI o M3U nombra un archivo que no está en esa carpeta. Revisa los nombres y envía la carpeta entera.',pick:'Seleccionar carpeta del juego',send:'Enviar carpeta',resume:'Reanudar envío',pause:'Pausar',discard:'Descartar subida',
 receiving:'Subiendo',paused:'En pausa. Selecciona la misma carpeta para continuar.',ready:'Esperando a la consola',validating:'Comprobando los archivos',files:'archivos',done:'El juego está en la biblioteca de Arara.',dump_package:'Esos archivos no forman un juego de Xbox 360 completo.',dump_exists:'Ese juego ya está en la consola. Elimínalo de la biblioteca antes de subirlo otra vez.',
 dump_files:'Esa carpeta no es un juego completo: faltan eboot.bin, sce_sys/param.sfo o los módulos de sce_module.',dump_multiple:'Hay más de un juego en esa carpeta. Selecciona la carpeta de uno solo.',dump_path:'Hay un archivo con un nombre que la consola no admite.',dump_limit:'La carpeta tiene demasiados archivos.',
 dump_title:'Ese no es God of War III Remastered (CUSA01623, CUSA01715 o CUSA01720).',dump_encrypted:'El eboot.bin está cifrado. Hace falta un volcado descifrado de tu juego.',dump_damaged:'Un archivo llegó incompleto al disco. Descártalo y súbelo de nuevo.',dump_other:'Hay una subida pendiente de otra carpeta. Continúa con ella o descártala.',
 exists:'God of War III ya está en este almacenamiento. Elimínalo de la biblioteca antes de subirlo otra vez.',
 remove_ps2:'Borra solo el archivo del juego. Las tarjetas de memoria y las partidas se conservan. No se puede deshacer.',remove_classic:'Borra solo los archivos del juego. Las partidas y los estados guardados se quedan en la consola. No se puede deshacer.',classic_tracks:'Las pistas de este juego comparten la carpeta con otros archivos; bórralo desde el gestor de archivos de Arara.',remove_native:'Borra solo los archivos del juego. Tus partidas se quedan en la consola. No se puede deshacer.',remove_x360:'Borra solo el juego. Las actualizaciones, los DLC, las partidas y los logros se conservan. No se puede deshacer.',
 saves:'Partidas',none:'Todavía no hay partidas guardadas.',loading:'Leyendo las partidas…',failed:'No se pudieron leer las partidas.',note:'Solo aparecen partidas completas. Descarga una copia en ZIP para guardarla.',download:'Descargar',
 dump_root:'El juego está suelto en la carpeta de juegos; muévelo a una subcarpeta para poder borrarlo.',dump_shared:'Hay otros juegos dentro de la carpeta de God of War III; no se borró nada.',refused:'La consola rechazó el envío.'
}:{
 title:'Games in a folder',hint:'God of War III Remastered: the extracted, decrypted game folder, with eboot.bin, sce_sys and sce_module (no PKG). Xbox 360 (GOD): the folder that has the game file and its .data folder. PlayStation, Saturn, PC Engine CD and Dreamcast: the folder with the CUE, GDI or M3U and its tracks.',console:'The disc\'s console',dump_disc:'The CUE, GDI or M3U names a file that is not in that folder. Check the names and send the whole folder.',pick:'Choose game folder',send:'Send folder',resume:'Resume upload',pause:'Pause',discard:'Discard upload',
 receiving:'Uploading',paused:'Paused. Choose the same folder to continue.',ready:'Waiting for the console',validating:'Checking the files',files:'files',done:'The game is in the Arara library.',dump_package:'Those files do not make a whole Xbox 360 game.',dump_exists:'That game is already on the console. Delete it from the library before uploading again.',
 dump_files:'That folder is not a whole game: eboot.bin, sce_sys/param.sfo or the sce_module files are missing.',dump_multiple:'There is more than one game in that folder. Choose the folder of one.',dump_path:'A file has a name the console cannot hold.',dump_limit:'The folder has too many files.',
 dump_title:'That is not God of War III Remastered (CUSA01623, CUSA01715 or CUSA01720).',dump_encrypted:'eboot.bin is encrypted. A decrypted dump of your game is needed.',dump_damaged:'A file reached the disk incomplete. Discard it and upload again.',dump_other:'An upload of another folder is pending. Continue with that one or discard it.',
 exists:'God of War III is already in this storage. Delete it from the library before uploading again.',
 remove_ps2:'Deletes only the game file. Memory cards and saves stay. This cannot be undone.',remove_classic:'Deletes only the game\'s files. Its saves and save states stay on the console. This cannot be undone.',classic_tracks:'This game\'s tracks share their folder with other files; delete it from Arara\'s file manager.',remove_native:'Deletes only the game files. Your saves stay on the console. This cannot be undone.',remove_x360:'Deletes only the game. Updates, DLC, saves and achievements are kept. This cannot be undone.',
 saves:'Saves',none:'No saves yet.',loading:'Reading the saves…',failed:'The saves could not be read.',note:'Only finished saves are listed. Download a ZIP copy to keep.',download:'Download',
 dump_root:'The game sits loose in the games folder; move it into a subfolder to delete it.',dump_shared:'Other games are inside the God of War III folder; nothing was deleted.',refused:'The console refused the upload.'
};
for(const [id,key]of[['dump-title','title'],['dump-console-label','console'],['dump-hint','hint'],['dump-pick','pick'],['dump-send','send'],['dump-pause','pause'],['dump-discard','discard'],['native-saves-title','saves'],['native-saves-note','note']])$(id).textContent=dumpWords[key];
// A refusal this page has no words for is told with its code: never as a lost connection.
const dumpReason=error=>dumpWords[error.message]||words[error.message]||dumpWords.refused+' ('+error.message+')';
/// An Xbox 360 game on demand: a file and, beside it, "<file>.data" with Data0000, Data0001...
function planPackage(entries){
 const groups=new Map();
 for(const {file,path}of entries){
  const folder=path[path.length-2]||'';if(!/^Data\d{4}$/i.test(path[path.length-1])||!folder.endsWith('.data'))continue;
  const name=folder.slice(0,-5),key=[...path.slice(0,-2),name].join('/');
  if(!groups.has(key))groups.set(key,{name,data:[]});groups.get(key).data.push([folder+'/'+path[path.length-1],file]);
 }
 const found=[...groups].map(([key,game])=>({...game,head:entries.find(e=>e.path.join('/')===key)?.file})).filter(game=>game.head);
 if(!found.length)throw Error('dump_files');if(found.length>1)throw Error('dump_multiple');
 const files=new Map([[found[0].name,found[0].head],...found[0].data]);
 return {files,bytes:[...files.values()].reduce((a,f)=>a+f.size,0)};
}
/// A classic console's disc in several files: the folder with its list (.cue, .gdi, .m3u, .ccd) and the
/// tracks beside it, sent as "<console>/<game>/<file>". A .gdi is the Dreamcast's; for a .cue the folder's
/// name may say the console (saturn, pcecd...), else the player picks it (PlayStation first).
const discList=/\.(cue|gdi|m3u|ccd)$/i,discTrack=/\.(bin|img|sub|iso|raw|wav|chd|sbi)$/i;
function discConsole(folder,chosen){
 const parts=folder.map(p=>p.toLowerCase());
 if(parts.some(p=>['saturn','sega saturn'].includes(p)))return 'saturn';
 if(parts.some(p=>['pcecd','pce-cd','pce cd','pc engine cd','turbografx-cd','tg16cd'].includes(p)))return 'pcecd';
 if(parts.some(p=>['dreamcast','dc'].includes(p)))return 'dreamcast';
 return chosen||'ps1';
}
function planDisc(entries,chosen){
 const lists=entries.filter(e=>discList.test(e.path[e.path.length-1]));
 if(!lists.length)return null;
 const folder=lists[0].path.slice(0,-1),key=folder.join('/');
 if(lists.some(e=>e.path.slice(0,-1).join('/')!==key))throw Error('dump_multiple');
 const gdi=lists.some(e=>/\.gdi$/i.test(e.path[e.path.length-1])),console=gdi?'dreamcast':discConsole(folder,chosen);
 const head=lists.find(e=>/\.m3u$/i.test(e.path[e.path.length-1]))||lists[0];
 const game=((folder[folder.length-1]||head.path[head.path.length-1].replace(/\.[^.]+$/,'')).replace(/[\\:<>"|?*\u0000-\u001f]/g,'_').replace(/[. ]+$/,'').slice(0,100))||'Disc';
 const plan=new Map();let bytes=0;
 for(const {file,path}of entries){
  const name=path[path.length-1];
  if(path.slice(0,-1).join('/')!==key||!(discList.test(name)||discTrack.test(name)))continue;
  plan.set(console+'/'+game+'/'+name,file);bytes+=file.size;
 }
 return {files:plan,bytes,disc:true,console,fixed:gdi||discConsole(folder,'')!=='ps1'};
}
/// The files of the one game in a chosen folder, at any depth, named as the console keeps them.
function planDump(files,chosen){
 const entries=files.map(file=>({file,path:(file.webkitRelativePath||file.name).split('/')})),paths=new Set(entries.map(e=>e.path.join('/').toLowerCase()));
 const roots=entries.filter(e=>e.path.slice(-2).join('/').toLowerCase()==='sce_sys/param.sfo').map(e=>e.path.slice(0,-2))
  .filter(root=>paths.has([...root,'eboot.bin'].join('/').toLowerCase()));
 if(!roots.length)return planDisc(entries,chosen)||planPackage(entries);if(roots.length>1)throw Error('dump_multiple');
 const root=roots[0],plan=new Map();let bytes=0;
 for(const {file,path}of entries){
  const inside=path.slice(root.length);
  if(!inside.length||root.some((part,i)=>part!==path[i])||/^(\.ds_store|thumbs\.db|desktop\.ini|\._.*)$/i.test(inside[inside.length-1]))continue;
  plan.set(inside.join('/'),file);bytes+=file.size;
 }
 return {files:plan,bytes};
}
function patchDump(url,offset,blob){return new Promise((resolve,reject)=>{
 const xhr=new XMLHttpRequest();currentXHR=xhr;xhr.open('PATCH',url);
 for(const [key,value]of Object.entries(headers({'Content-Type':'application/offset+octet-stream','Upload-Offset':String(offset)})))xhr.setRequestHeader(key,value);
 xhr.onload=()=>{currentXHR=null;let body={};try{body=JSON.parse(xhr.responseText);}catch{}if(xhr.status===200)resolve(body);else reject(Error(xhr.status===401?'lost':body.error||'interrupted'));};
 xhr.onerror=()=>{currentXHR=null;reject(Error('interrupted'));};xhr.onabort=()=>{currentXHR=null;reject(Error('paused'));};xhr.send(blob);
});}
async function sendDump(plan){
 const list=JSON.stringify({destination:where,files:[...plan.files].map(([path,file])=>[path,file.size])});
 const open=async()=>(await api('/api/v1/dumps',{method:'POST',headers:{'Content-Type':'application/json'},body:list})).json();
 let next=await open(),attempts=0,speeds=[];
 while(next.phase==='receiving'){
  if(dumpStopped)throw Error('paused');
  const file=plan.files.get(next.path);if(!file)throw Error('dump_other');
  const began=performance.now(),before=next.received;
  try{
   next=await patchDump('/api/v1/dumps/'+next.id+'/'+next.index,next.offset,file.slice(next.offset,Math.min(file.size,next.offset+chunk)));
   attempts=0;state.dump=next;
   speeds.push({bytes:next.received-before,time:Math.max(.001,(performance.now()-began)/1000)});if(speeds.length>24)speeds.shift();
   const speed=speeds.reduce((a,x)=>a+x.bytes,0)/speeds.reduce((a,x)=>a+x.time,0);
   $('dump-rate').textContent=words.speed+': '+mib(speed)+' MiB/s';$('dump-eta').textContent=words.eta+': '+formatDuration((next.length-next.received)/speed);
   renderDump();
  }catch(error){
   if(dumpStopped||!['interrupted','offset','busy'].includes(error.message)||attempts++>=5)throw error;
   await delay(Math.min(3000,250*2**attempts));if(dumpStopped)throw Error('paused');
   // The console knows what it really kept. Still offline: try again on the next turn.
   try{next=await open();}catch(failure){if(!['interrupted','busy'].includes(failure.message)&&!(failure instanceof TypeError))throw failure;}
  }
 }
 for(;;){await refresh();const s=state.dump||{};if(s.phase==='complete')return;if(s.error)throw Error(s.error);if(dumpStopped||s.phase==='paused')throw Error('paused');await delay(500);}
}
function renderDump(){
 const d=state.dump||{},pending=!!d.id&&d.phase!=='complete',finishing=d.phase==='ready'||d.phase==='validating';
 $('dump-box').hidden=!d.supported||ps2GameMode;if($('dump-box').hidden)return;
 if(pending&&!running&&!state.transfer?.id){where=d.destination==='developer'?'developer':'internal';}
 for(const id of ['internal','developer'])if(pending||dumpRunning){$('where-'+id).disabled=true;$('where-'+id).setAttribute('aria-selected',String(where===id));}
 $('dump-folder').disabled=dumpRunning;
 $('dump-console-field').hidden=!dumpPlan?.disc||dumpPlan.fixed;$('dump-console').disabled=dumpRunning;
 $('dump-send').disabled=!dumpPlan||dumpRunning||finishing||running||contentRunning||systemRunning||!!state.system?.busy||!!state.transfer?.busy||!!state.content?.busy;
 $('dump-pause').hidden=!pending||finishing||!dumpRunning;$('dump-discard').hidden=!pending||finishing||dumpRunning;
 $('dump-status').hidden=!pending;
 $('dump-job').textContent=(dumpWords[d.phase==='receiving'&&!dumpRunning?'paused':d.phase]||'')+(d.path&&dumpRunning?' · '+d.path:'');
 $('dump-percent').textContent=percent(d.received||0,d.length);$('dump-progress').value=d.length?Math.min(1,(d.received||0)/d.length):0;
 if(d.error&&!dumpRunning)$('dump-note').textContent=dumpReason(Error(d.error));
}
function pickDump(){
 dumpPlan=null;$('dump-note').textContent='';$('dump-picked').textContent='';
 const files=Array.from($('dump-folder').files||[]);
 if(files.length)try{dumpPlan=planDump(files,$('dump-console').value);$('dump-picked').textContent=dumpPlan.files.size+' '+dumpWords.files+' · '+size(dumpPlan.bytes);}catch(error){$('dump-note').textContent=dumpReason(error);}
 renderDump();
}
$('dump-folder').addEventListener('change',pickDump);$('dump-console').addEventListener('change',pickDump);
$('dump-send').addEventListener('click',async()=>{
 if(dumpRunning||!dumpPlan)return;
 dumpRunning=true;dumpStopped=false;$('dump-note').textContent='';render();let note='';
 try{await sendDump(dumpPlan);note=dumpWords.done;dumpPlan=null;$('dump-folder').value='';$('dump-picked').textContent='';}
 catch(error){note=error.message==='paused'?'':dumpReason(error instanceof TypeError?Error('interrupted'):error);}
 finally{dumpRunning=false;$('dump-rate').textContent=$('dump-eta').textContent='';try{await refresh();}catch{}$('dump-note').textContent=note;renderDump();}
});
async function controlDump(action){
 dumpStopped=true;if(currentXHR&&dumpRunning)currentXHR.abort();
 try{await refresh();const id=state.dump?.id;if(!id)return;
 for(let retry=0;;retry++)try{await api('/api/v1/dumps/'+id+(action==='pause'?'/pause':''),{method:action==='pause'?'POST':'DELETE'});break;}
 catch(error){if(error.message!=='busy'||retry>=15)throw error;await delay(100);}
 $('dump-note').textContent='';await refresh();}catch(error){$('dump-note').textContent=dumpReason(error);}
}
$('dump-pause').addEventListener('click',()=>controlDump('pause'));$('dump-discard').addEventListener('click',()=>controlDump('discard'));
async function loadNativeSaves(id){
 try{const data=await(await api('/api/v1/library/'+id+'/saves')).json();if(id===gameId)nativeSaves=data.saves;}
 catch{if(id===gameId)nativeSaves='failed';}
 if(id===gameId){drawnSaves='';renderNativeSaves();}
}
let drawnSaves='';
function renderNativeSaves(){
 const key=gameId+':'+JSON.stringify(nativeSaves)+saveDownloading;if(key===drawnSaves)return;drawnSaves=key;
 if(!Array.isArray(nativeSaves)||!nativeSaves.length){$('native-saves').replaceChildren(node('li','empty',nativeSaves==='failed'?dumpWords.failed:nativeSaves?dumpWords.none:dumpWords.loading));return;}
 $('native-saves').replaceChildren(...nativeSaves.map(save=>{
  const row=node('li'),text=node('span'),slot=save.id.split('/').pop(),button=node('button','',dumpWords.download);
  text.append(node('b','',save.subtitle||save.title||slot),node('small','',[save.detail,save.modified?new Date(save.modified*1000).toLocaleString():'',save.bytes<1048576?Math.ceil(save.bytes/1024)+' KiB':size(save.bytes),slot].filter(Boolean).join(' · ')));
  button.type='button';button.disabled=saveDownloading;button.addEventListener('click',()=>downloadNativeSave(save.id,slot));
  row.append(text,button);return row;
 }));
}
async function downloadNativeSave(id,slot){
 if(saveDownloading)return;saveDownloading=true;renderNativeSaves();
 try{
  const blob=await(await api('/api/v1/library/'+gameId+'/saves/file?id='+encodeURIComponent(id))).blob(),url=URL.createObjectURL(blob),link=document.createElement('a');
  link.href=url;link.download='GodOfWarIII-'+slot.replace(/[^A-Za-z0-9_-]/g,'_')+'.zip';link.click();setTimeout(()=>URL.revokeObjectURL(url),60000);
 }catch(error){$('message').textContent=libraryReason(error);}
 saveDownloading=false;renderNativeSaves();
}

// Library: the console's games, each opening into its updates and DLC. An upload is installed
// in internal storage by the console's content import; a deletion runs there too, after the
// same second press the console asks for.
const libraryWords=pt?{
 title:'Sua biblioteca',intro:'Abra um jogo para gerenciar suas atualizações, DLC e save, ou para apagá-lo.',empty:'Ainda não há jogos.',back:'← Biblioteca',
 update:'Atualizações',dlc:'DLC',none_update:'Nenhuma atualização instalada.',none_dlc:'Nenhum DLC instalado.',pick_update:'Selecionar NSP, NSZ, XCI ou XCZ de atualização',pick_dlc:'Selecionar NSP, NSZ, XCI ou XCZ de DLC',
 send:'Enviar e instalar',remove_game:'Apagar jogo',remove:'Apagar',confirm:'Clique de novo para confirmar',external_item:'Pasta externa',
 warning:'O jogo, suas atualizações e DLC saem deste console. Saves, sessões Pulse, conquistas, mods e cheats ficam guardados.',
 external:'Este jogo está em uma pasta externa; o Arara não apaga arquivos de lá.',removing:'Apagando…',removed_game:'Jogo apagado.',removed:'Conteúdo apagado.',
 ready:'Aguardando instalação',validating:'Instalando',complete:'Instalado',idle:'Escolha arquivos para instalar.',failed:'Não foi possível concluir a operação.',
 game:'O jogo não está mais na biblioteca ou não pôde ser apagado.',content:'Não foi possível apagar esse conteúdo.',saves:'O jogo foi apagado, mas alguns saves não puderam ser removidos.',
 wrong_game:'Esse pacote pertence a outro jogo.',kind:'O pacote não é do tipo escolhido (atualização ou DLC).',conflict:'Já existe uma versão conflitante desse conteúdo.',
 hash:'O pacote está danificado.',requirements:'O pacote exige uma versão mais nova do jogo ou do firmware.',unsupported:'Esse pacote não é compatível.',invalid:'O pacote não é válido.',metadata:'Recarregue a página e tente de novo.',
 loc_internal:'Interno',loc_developer:'Dev (D:)',to_developer:'Mover para D:',to_internal:'Mover para interno',
 move_dev_title:'Copia para o armazenamento dev (D:) e libera espaço interno. Ele é apagado se você mudar seu tamanho.',move_internal_title:'Copia de volta para o armazenamento interno do app.',
 moving:'Movendo…',moving_to_developer:'Movendo para D:',moving_to_internal:'Movendo para interno',moved_developer:'Movido para o armazenamento dev (D:).',moved_internal:'Movido para o armazenamento interno.',
 unlink:'Remover da lista',unlink_title:'Tira da lista do Arara. O arquivo da pasta externa não é apagado.',unlinked:'Removido da lista; o arquivo continua na pasta externa.',
 no_room:'não cabe',no_room_title:'Faltam {need} livres no destino.',
 copy_internal:'Copiar para interno',copy_developer:'Copiar para D:',copy_internal_title:'Faz uma cópia no armazenamento interno do app. O arquivo da pasta externa não é tocado.',copy_dev_title:'Faz uma cópia no armazenamento dev (D:). O arquivo da pasta externa não é tocado. Ela é apagada se você mudar o tamanho do armazenamento.',
 copying_to_internal:'Copiando para interno',copying_to_developer:'Copiando para D:',copied_internal:'Copiado para o armazenamento interno.',copied_developer:'Copiado para o armazenamento dev (D:).',
 move_failed:'Não foi possível mover; o conteúdo continua onde estava.',destination:'O armazenamento dev (D:) não está disponível. Configure-o no Dev Home → Manage dev storage.',
 missing:'A cópia não está mais no console (o armazenamento dev é apagado ao mudar de tamanho). Apague-a e envie de novo.',
 where_internal:'Armazenamento interno',where_developer:'Armazenamento dev (D:)',
 where_internal_hint:'Fica no espaço do app · <b>{free}</b> livres.',where_developer_hint:'Fica no D: · <b>{free}</b> livres. É apagado se você mudar o tamanho do armazenamento dev.'
}:es?{
 title:'Tu biblioteca',intro:'Abre un juego para gestionar sus actualizaciones, DLC y partida, o para eliminarlo.',empty:'Todavía no hay juegos.',back:'← Biblioteca',
 update:'Actualizaciones',dlc:'DLC',none_update:'No hay actualizaciones instaladas.',none_dlc:'No hay DLC instalados.',pick_update:'Seleccionar NSP, NSZ, XCI o XCZ de actualización',pick_dlc:'Seleccionar NSP, NSZ, XCI o XCZ de DLC',
 send:'Subir e instalar',remove_game:'Eliminar juego',remove:'Eliminar',confirm:'Pulsa otra vez para confirmar',external_item:'Carpeta externa',
 warning:'El juego, sus actualizaciones y DLC se quitan de esta consola. Las partidas, sesiones Pulse, logros, mods y trucos se conservan.',
 external:'Este juego está en una carpeta externa; Arara no borra archivos de ahí.',removing:'Eliminando…',removed_game:'Juego eliminado.',removed:'Contenido eliminado.',
 ready:'Esperando a instalar',validating:'Instalando',complete:'Instalado',idle:'Selecciona archivos para instalar.',failed:'No se pudo completar la operación.',
 game:'El juego ya no está en la biblioteca o no se pudo eliminar.',content:'No se pudo eliminar ese contenido.',saves:'El juego se eliminó, pero algunas partidas no se pudieron borrar.',
 wrong_game:'Ese paquete es de otro juego.',kind:'El paquete no es del tipo elegido (actualización o DLC).',conflict:'Ya hay una versión de ese contenido que choca con esta.',
 hash:'El paquete está dañado.',requirements:'El paquete necesita una versión más nueva del juego o del firmware.',unsupported:'Ese paquete no es compatible.',invalid:'El paquete no es válido.',metadata:'Recarga la página y vuelve a intentarlo.',
 loc_internal:'Interno',loc_developer:'Dev (D:)',to_developer:'Mover a D:',to_internal:'Mover a interno',
 move_dev_title:'Lo copia al almacenamiento dev (D:) y libera espacio interno. Se borra si cambias su tamaño.',move_internal_title:'Lo copia de vuelta al almacenamiento interno de la app.',
 moving:'Moviendo…',moving_to_developer:'Moviendo a D:',moving_to_internal:'Moviendo a interno',moved_developer:'Movido al almacenamiento dev (D:).',moved_internal:'Movido al almacenamiento interno.',
 unlink:'Quitar',unlink_title:'Lo quita de la lista de Arara. El archivo de la carpeta externa no se borra.',unlinked:'Quitado de la lista; el archivo sigue en la carpeta externa.',
 no_room:'no cabe',no_room_title:'Faltan {need} libres en el destino.',
 copy_internal:'Copiar a interno',copy_developer:'Copiar a D:',copy_internal_title:'Hace una copia en el almacenamiento interno de la app. El archivo de la carpeta externa no se toca.',copy_dev_title:'Hace una copia en el almacenamiento dev (D:). El archivo de la carpeta externa no se toca. Se borra si cambias el tamaño de ese almacenamiento.',
 copying_to_internal:'Copiando a interno',copying_to_developer:'Copiando a D:',copied_internal:'Copiado al almacenamiento interno.',copied_developer:'Copiado al almacenamiento dev (D:).',
 move_failed:'No se pudo mover; el contenido sigue donde estaba.',destination:'El almacenamiento dev (D:) no está disponible. Configúralo en Dev Home → Manage dev storage.',
 missing:'La copia ya no está en la consola (el almacenamiento dev se borra al cambiar su tamaño). Elimínala y vuelve a subirla.',
 where_internal:'Almacenamiento interno',where_developer:'Almacenamiento dev (D:)',
 where_internal_hint:'Se guarda en el espacio de la app · <b>{free}</b> libres.',where_developer_hint:'Se guarda en D: · <b>{free}</b> libres. Se borra si cambias el tamaño del almacenamiento dev.'
}:{
 title:'Your library',intro:'Open a game to manage its updates, DLC and save, or to delete it.',empty:'No games yet.',back:'← Library',
 update:'Updates',dlc:'DLC',none_update:'No updates installed.',none_dlc:'No DLC installed.',pick_update:'Choose update NSP, NSZ, XCI or XCZ files',pick_dlc:'Choose DLC NSP, NSZ, XCI or XCZ files',
 send:'Upload and install',remove_game:'Delete game',remove:'Delete',confirm:'Click again to confirm',external_item:'External folder',
 warning:'The game, its updates and DLC are removed from this console. Saves, Pulse sessions, achievements, mods and cheats are kept.',
 external:'This game is in an external folder; Arara does not delete files there.',removing:'Deleting…',removed_game:'Game deleted.',removed:'Content deleted.',
 ready:'Waiting to install',validating:'Installing',complete:'Installed',idle:'Choose files to install.',failed:'The operation could not be completed.',
 game:'The game is no longer in the library or could not be deleted.',content:'That content could not be deleted.',saves:'The game was deleted, but some saves could not be removed.',
 wrong_game:'That package belongs to another game.',kind:'The package is not the chosen kind (update or DLC).',conflict:'A conflicting version of this content is already installed.',
 hash:'The package is damaged.',requirements:'The package needs a newer game or firmware version.',unsupported:'That package is not supported.',invalid:'The package is not valid.',metadata:'Reload this page and try again.',
 loc_internal:'Internal',loc_developer:'Dev (D:)',to_developer:'Move to D:',to_internal:'Move to internal',
 move_dev_title:'Copies it to Dev storage (D:) and frees internal space. That storage is erased if you change its size.',move_internal_title:'Copies it back to the app\'s internal storage.',
 moving:'Moving…',moving_to_developer:'Moving to D:',moving_to_internal:'Moving to internal',moved_developer:'Moved to Dev storage (D:).',moved_internal:'Moved to internal storage.',
 unlink:'Remove from list',unlink_title:'Removes it from the Arara list. The file in the external folder is not deleted.',unlinked:'Removed from the list; the file stays in the external folder.',
 no_room:'does not fit',no_room_title:'{need} more free space is needed there.',
 copy_internal:'Copy to internal',copy_developer:'Copy to D:',copy_internal_title:'Makes a copy in the app\'s internal storage. The file in the external folder is not touched.',copy_dev_title:'Makes a copy in Dev storage (D:). The file in the external folder is not touched. It is erased if you change that storage\'s size.',
 copying_to_internal:'Copying to internal',copying_to_developer:'Copying to D:',copied_internal:'Copied to internal storage.',copied_developer:'Copied to Dev storage (D:).',
 move_failed:'It could not be moved; the content stays where it was.',destination:'Dev storage (D:) is not available. Set it up in Dev Home → Manage dev storage.',
 missing:'The copy is no longer on the console (Dev storage is erased when its size changes). Delete it and upload it again.',
 where_internal:'Internal storage',where_developer:'Dev storage (D:)',
 where_internal_hint:'Kept in the app\'s space · <b>{free}</b> free.',where_developer_hint:'Kept on D: · <b>{free}</b> free. It is erased if you change the Dev storage size.'};
for(const [id,key]of [['library-title','title'],['library-intro','intro'],['library-empty','empty'],['game-back','back'],['upload-back','back'],['game-warning','warning'],
 ['kind-update','update'],['kind-dlc','dlc'],['content-send','send'],['content-pick','pick_update'],
 ['content-where-internal-label','where_internal'],['content-where-developer-label','where_developer']])$(id).textContent=libraryWords[key];
for(const [id,key]of [['content-drop','files-drop'],['content-pause','pause'],['content-discard','discard']])if(words[key])$(id).textContent=words[key];
const libraryReason=error=>String(error.message).startsWith('x360_other:')?x360Words.x360_other+error.message.slice(11):x360Words[error.message]||libraryWords[error.message]||dumpWords[error.message]||words[error.message]||libraryWords.failed;
// A game's save: downloaded as a .zip, loaded from an archive the player made anywhere. The file
// is checked here first so a wrong one never spends an upload; the console checks it all again.
const saveWords=pt?{
 tab:'Save',intro:'Baixe o save deste jogo como .zip, ou carregue um feito aqui, em outro console ou no PC.',download:'Baixar save',downloaded:'Save baixado.',
 pick:'Selecionar o save (.zip, .7z ou .rar)',drop:'ou arraste-o para cá',send:'Carregar save',choose:'Selecione o arquivo do save.',
 warning:'Carregar substitui o save atual deste jogo. O anterior é guardado como cópia no console.',loaded:'Save carregado. Se havia um, o anterior foi guardado como cópia no console.',
 help:'Como o arquivo deve ser?',
 direct:'✔ Os arquivos do save direto',inside:'✔ Ou dentro da pasta do jogo',archive_name:'save.zip',file1:'arquivo do save',more:'pasta/…',
 pc:'No PC (Eden ou yuzu): clique com o botão direito no jogo → Abrir pasta de save e comprima o que há dentro (ou a pasta inteira). Do Ryujinx serve a pasta …/bis/user/save/<número>/0.',
 rules:'✘ Sem senha · ✘ Sem jogos nem atualizações (.nsp/.xci/.nsz/.xcz) · ✘ Sem saves de outros jogos · Máximo de 1 GiB.',
 save_file:'Escolha um arquivo .zip, .7z ou .rar com o save.',save_limit:'O arquivo é grande demais para ser um save (máx. 1 GiB e 8192 arquivos).',
 not_archive:'O arquivo não é um compactado válido (foi renomeado para .zip?).',file_empty:'O arquivo está vazio.',
 archive:'O compactado está danificado ou incompleto. Crie-o de novo.',encrypted:'O compactado tem senha. Crie-o sem senha.',
 empty:'O compactado não tem nenhum arquivo de save.',archive_unsafe:'O compactado tem caminhos não permitidos e não será usado: «{detail}».',
 bad_name:'Há arquivos com nomes que o console não aceita: «{detail}». Renomeie-os.',not_save:'Isto parece um jogo ou uma atualização, não um save: «{detail}».',
 wrong_game:'Este save é de outro jogo. Encontrado: {detail}. Esperado: a pasta {game}/ ou os arquivos direto.',
 save_folder:'O save está dentro da pasta «{detail}» e não dá para saber se ela faz parte dele. Comprima o que há dentro, sem a pasta. Se a pasta for mesmo do jogo, jogue até salvar uma vez e carregue de novo.',
 save_unknown:'A pasta «{detail}» não tem nada em comum com o save deste jogo. Pode estar danificada ou ser de outro jogo, por isso não foi carregada. Abra-a e confira.',
 space:'Não há espaço livre suficiente no console.',profile:'Não há um usuário no Arara. Abra um jogo uma vez e tente de novo.',
 disk:'Não foi possível guardar o save; o anterior foi mantido.',export_disk:'Não foi possível ler o save no console.',
 no_save:'Este jogo ainda não tem save neste console.',failed:'Não foi possível carregar o save; o anterior foi mantido.'
}:es?{
 tab:'Partida',intro:'Descarga la partida de este juego como .zip, o carga una hecha aquí, en otra consola o en el PC.',download:'Descargar partida',downloaded:'Partida descargada.',
 pick:'Seleccionar la partida (.zip, .7z o .rar)',drop:'o suéltala aquí',send:'Cargar partida',choose:'Selecciona el archivo de la partida.',
 warning:'Cargar reemplaza la partida actual de este juego. La anterior se guarda como copia en la consola.',loaded:'Partida cargada. Si había una, la anterior se guardó como copia en la consola.',
 help:'¿Cómo debe ser el archivo?',
 direct:'✔ Los archivos de la partida directamente',inside:'✔ O dentro de la carpeta del juego',archive_name:'partida.zip',file1:'archivo de la partida',more:'carpeta/…',
 pc:'En el PC (Eden o yuzu): clic derecho en el juego → Abrir carpeta de partida, y comprime lo que hay dentro (o la carpeta entera). De Ryujinx vale la carpeta …/bis/user/save/<número>/0.',
 rules:'✘ Sin contraseña · ✘ Sin juegos ni actualizaciones (.nsp/.xci/.nsz/.xcz) · ✘ Sin partidas de otros juegos · Máximo 1 GiB.',
 save_file:'Elige un archivo .zip, .7z o .rar con la partida.',save_limit:'El archivo es demasiado grande para ser una partida (máx. 1 GiB y 8192 archivos).',
 not_archive:'El archivo no es un comprimido válido (¿se renombró a .zip?).',file_empty:'El archivo está vacío.',
 archive:'El comprimido está dañado o incompleto. Vuelve a crearlo.',encrypted:'El comprimido tiene contraseña. Créalo sin contraseña.',
 empty:'El comprimido no tiene ningún archivo de partida.',archive_unsafe:'El comprimido tiene rutas no permitidas y no se usará: «{detail}».',
 bad_name:'Hay archivos con nombres que la consola no admite: «{detail}». Renómbralos.',not_save:'Esto parece un juego o una actualización, no una partida: «{detail}».',
 wrong_game:'Esta partida es de otro juego. Encontrado: {detail}. Se esperaba la carpeta {game}/ o los archivos directamente.',
 save_folder:'La partida está dentro de la carpeta «{detail}» y no se puede saber si es parte de ella. Comprime lo que hay dentro, sin la carpeta. Si la carpeta sí es del juego, juega hasta guardar una vez y vuelve a cargarla.',
 save_unknown:'La carpeta «{detail}» no tiene nada en común con la partida de este juego. Puede estar dañada o ser de otro juego, así que no se cargó. Ábrela y revísala.',
 space:'No hay espacio libre suficiente en la consola.',profile:'No hay un usuario en Arara. Abre un juego una vez y vuelve a intentarlo.',
 disk:'No se pudo guardar la partida; la anterior se conserva.',export_disk:'No se pudo leer la partida en la consola.',
 no_save:'Este juego todavía no tiene partida en esta consola.',failed:'No se pudo cargar la partida; la anterior se conserva.'
}:{
 tab:'Save',intro:'Download this game\'s save as a .zip, or load one made here, on another console or on a PC.',download:'Download save',downloaded:'Save downloaded.',
 pick:'Choose the save (.zip, .7z or .rar)',drop:'or drop it here',send:'Load save',choose:'Choose the save file.',
 warning:'Loading replaces this game\'s current save. The previous one is kept as a copy on the console.',loaded:'Save loaded. If there was one, the previous save was kept as a copy on the console.',
 help:'What should the file look like?',
 direct:'✔ The save files directly',inside:'✔ Or inside the game\'s folder',archive_name:'save.zip',file1:'save file',more:'folder/…',
 pc:'On a PC (Eden or yuzu): right-click the game → Open Save Data Location, and compress what is inside (or the whole folder). From Ryujinx, the …/bis/user/save/<number>/0 folder works.',
 rules:'✘ No password · ✘ No games or updates (.nsp/.xci/.nsz/.xcz) · ✘ No saves of other games · 1 GiB at most.',
 save_file:'Choose a .zip, .7z or .rar file with the save.',save_limit:'The file is too large to be a save (1 GiB and 8192 files at most).',
 not_archive:'The file is not a valid archive (was it renamed to .zip?).',file_empty:'The file is empty.',
 archive:'The archive is damaged or incomplete. Create it again.',encrypted:'The archive has a password. Create it without one.',
 empty:'The archive has no save files.',archive_unsafe:'The archive has paths that are not allowed and will not be used: «{detail}».',
 bad_name:'Some files have names the console does not accept: «{detail}». Rename them.',not_save:'This looks like a game or an update, not a save: «{detail}».',
 wrong_game:'This save belongs to another game. Found: {detail}. Expected: the {game}/ folder or the files directly.',
 save_folder:'The save is inside the folder «{detail}», and there is no way to tell whether it is part of the save. Compress what is inside, without the folder. If the folder really belongs to the game, play until it saves once and load it again.',
 save_unknown:'The folder «{detail}» has nothing in common with this game\'s save. It may be damaged or from another game, so it was not loaded. Open it and check.',
 space:'There is not enough free space on the console.',profile:'There is no user in Arara. Open a game once and try again.',
 disk:'The save could not be written; the previous one was kept.',export_disk:'The save could not be read on the console.',
 no_save:'This game has no save on this console yet.',failed:'The save could not be loaded; the previous one was kept.'};
// The errors the guide answers: what the archive holds, not how it travelled.
const saveFolderWords=pt?{pick:'Importar pasta de backup',review:'Importar para este jogo e manter uma cópia do save atual',multiple:'Há mais de um save deste jogo no backup. Selecione a pasta de apenas um perfil.',missing:'Não encontrei o jogo nesta pasta. Selecione a pasta identificada pelo ID do jogo.',files:'arquivos',ready:'Pasta encontrada',confirm:'Confirme a importação da pasta.',unsafe:'A pasta contém nomes ou caminhos inválidos.'}:es?{pick:'Importar carpeta de copia',review:'Importar a este juego y conservar una copia de la partida actual',multiple:'Hay varias partidas de este juego. Selecciona la carpeta de un solo perfil.',missing:'No se encontró este juego. Selecciona la carpeta con su ID.',files:'archivos',ready:'Carpeta encontrada',confirm:'Confirma la importación.',unsafe:'La carpeta contiene rutas o nombres no válidos.'}:{pick:'Import backup folder',review:'Import into this game and keep a copy of its current save',multiple:'Multiple saves for this game were found. Choose a single profile folder.',missing:'This game was not found. Choose the folder named with its game ID.',files:'files',ready:'Folder found',confirm:'Confirm the folder import.',unsafe:'The folder contains invalid paths or names.'};
$('save-folder-label').textContent=saveFolderWords.pick;
$('save-folder-confirm-label').textContent=saveFolderWords.review;
saveWords.folder_device=pt?'Este save pertence ao dispositivo, não a um jogador. Selecione o backup do perfil antigo.':es?'Esta partida pertenece al dispositivo, no a un jugador. Selecciona la copia del perfil anterior.':'This is a device save, not a player save. Choose the old profile backup.';
Object.assign(saveWords,{folder_multiple:saveFolderWords.multiple,folder_missing:saveFolderWords.missing,folder_confirm:saveFolderWords.confirm,folder_unsafe:saveFolderWords.unsafe});
let saveFolderPlan=null;
function resetSaveFolder(){
 $('save-folder').value='';$('save-folder-confirm').checked=false;$('save-folder-preview').hidden=true;
 $('save-folder-summary').textContent='';saveFolderPlan=null;
}
// A backup can contain several games and profiles. Only one matching title root
// is accepted; never merge profiles or guess which copy should win.
function planSaveFolder(files,id){
 const title=id.toUpperCase(), groups=new Map();
 if(!/^[0-9A-F]{16}$/.test(title))throw Error('folder_missing');
 for(const file of files){
  const path=file.webkitRelativePath||'',parts=path.split('/');
  if(parts.length<2||parts.some(p=>!p||p==='.'||p==='..'||Array.from(p).some(c=>c.charCodeAt(0)<32||c.charCodeAt(0)===92||c===':')))throw Error('folder_unsafe');
  const i=parts.findIndex((p,j)=>j<parts.length-1&&p.toUpperCase()===title);
  if(i<0)continue;
  const root=parts.slice(0,i+1).join('/');
  if(!groups.has(root))groups.set(root,[]);
  groups.get(root).push({file,path:parts.slice(i+1).join('/')});
 }
 if(groups.size>1)throw Error('folder_multiple');
 if(!groups.size)throw Error('folder_missing');
 const [root,entries]=groups.entries().next().value;
 // New account/device layout has an explicit 0 wrapper; legacy saves do not.
 const ancestors=root.split('/').slice(0,-1).map(p=>p.toLowerCase());
 // This endpoint restores account saves only. Explicitly identified device saves
 // must not be copied into the active account's directory.
 if(ancestors.includes('device')||ancestors.includes('00000000000000000000000000000000'))throw Error('folder_device');
 const modern=ancestors.includes('account');
 const seen=new Set();let total=0;
 for(const e of entries){
  if(modern){if(!e.path.startsWith('0/'))throw Error('folder_unsafe');e.path=e.path.slice(2);}
  const key=e.path.toLowerCase();
  if(!key||seen.has(key))throw Error('folder_unsafe');
  seen.add(key);total+=e.file.size;
 }
 if(entries.length>8192||total>1073741824)throw Error('save_limit');
 return {root,entries,total,title};
}
// Plan a whole backup without merging profiles. A device save or an ambiguous
// game stays excluded; no choice made by the browser can override server validation.
function planSaveBatch(files,games){
 const titles=new Set(),byTitle=new Map(),results=[];
 for(const g of games){if(g.platform==="ps2"||g.platform==="native")continue;const id=String(g.id).toUpperCase();if(/^[0-9A-F]{16}$/.test(id))titles.add(id);}
 for(const file of files){
  const parts=(file.webkitRelativePath||'').split('/');
  const id=parts.slice(0,-1).map(p=>p.toUpperCase()).find(p=>titles.has(p));
  if(!id)continue;
  if(!byTitle.has(id))byTitle.set(id,[]);
  byTitle.get(id).push(file);
 }
 for(const g of games){
  const id=String(g.id).toUpperCase(),group=byTitle.get(id);
  if(!group||results.some(row=>row.id===id))continue;
  try{results.push({id,name:g.name,plan:planSaveFolder(group,id),error:''});}
  catch(error){results.push({id,name:g.name,plan:null,error:error.message});}
 }
 return results;
}
// Standard stored ZIP. CRC is calculated in bounded chunks; original File blobs
// are used as ZIP parts, so the whole backup is not read into an ArrayBuffer.
async function packSaveFolder(plan){
 const table=new Uint32Array(256);
 for(let i=0;i<256;i++){let c=i;for(let j=0;j<8;j++)c=(c>>>1)^((c&1)?0xedb88320:0);table[i]=c>>>0;}
 const local=[],central=[];let offset=0,centralSize=0;
 for(const e of plan.entries){
  const name=new TextEncoder().encode(plan.title+'/'+e.path);
  if(name.length>65535)throw Error('folder_unsafe');
  let crc=0xffffffff;
  for(let pos=0;pos<e.file.size;pos+=1048576){
   const bytes=new Uint8Array(await e.file.slice(pos,pos+1048576).arrayBuffer());
   for(const b of bytes)crc=(crc>>>8)^table[(crc^b)&255];
  }
  crc=(crc^0xffffffff)>>>0;
  const h=new Uint8Array(30+name.length),v=new DataView(h.buffer);
  v.setUint32(0,0x04034b50,true);v.setUint16(4,20,true);v.setUint16(6,0x800,true);
  v.setUint16(12,33,true);v.setUint32(14,crc,true);v.setUint32(18,e.file.size,true);v.setUint32(22,e.file.size,true);v.setUint16(26,name.length,true);h.set(name,30);
  const d=new Uint8Array(46+name.length),w=new DataView(d.buffer);
  w.setUint32(0,0x02014b50,true);w.setUint16(4,20,true);w.setUint16(6,20,true);w.setUint16(8,0x800,true);
  w.setUint16(14,33,true);w.setUint32(16,crc,true);w.setUint32(20,e.file.size,true);w.setUint32(24,e.file.size,true);w.setUint16(28,name.length,true);w.setUint32(42,offset,true);d.set(name,46);
  local.push(h,e.file);central.push(d);offset+=h.length+e.file.size;centralSize+=d.length;
  if(offset+centralSize+22>1073741824)throw Error('save_limit');
 }
 const end=new Uint8Array(22),v=new DataView(end.buffer);
 v.setUint32(0,0x06054b50,true);v.setUint16(8,plan.entries.length,true);v.setUint16(10,plan.entries.length,true);
 v.setUint32(12,centralSize,true);v.setUint32(16,offset,true);
 return new File([...local,...central,end],plan.title+'-save.zip',{type:'application/zip',lastModified:0});
}
const saveStructural=['empty','not_save','wrong_game','archive_unsafe','bad_name','not_archive','save_file','save_folder','save_unknown'];
for(const [id,key]of [['kind-save','tab'],['save-intro','intro'],['save-download','download'],['save-pick','pick'],['save-drop','drop'],['save-send','send'],
 ['save-warning','warning'],['save-help-toggle','help'],['save-error-help','help'],['save-pc','pc'],['save-rules','rules']])$(id).textContent=saveWords[key];
function saveTree(){
 const id=(gameId||'0100000000000000').toUpperCase(),w=saveWords;
 if(isX360()){$('save-tree').textContent=[x360Words.save_inside,'  '+w.archive_name,'  ├─ 00000001/','  └─ Headers/'].join('\n');return;}
 const left=[w.direct,'  '+w.archive_name,'  ├─ '+w.file1,'  └─ '+w.more,''];
 const right=[w.inside,'  '+w.archive_name,'  └─ '+id+'/','     ├─ '+w.file1,'     └─ '+w.more];
 const width=Math.max(...left.map(l=>l.length))+4;
 $('save-tree').textContent=left.map((l,i)=>l.padEnd(width)+right[i]).join('\n');
}
function showSaveHelp(open,flash){
 saveTree();$('save-help').hidden=!open;
 if(flash){$('save-help').classList.add('flash');setTimeout(()=>$('save-help').classList.remove('flash'),2000);}
}
// "word" or "word:detail", as the console reports it.
function saveError(error,download){
 const text=String(error&&error.message||error),colon=text.indexOf(':');
 let word=colon<0?text:text.slice(0,colon);const detail=colon<0?'':text.slice(colon+1);
 if(download&&word==='disk')word='export_disk';
 const message=(x360Words[word]||saveWords[word]||libraryWords[word]||words[word]||saveWords.failed).replace('{detail}',detail||'?').replace('{game}',(gameId||'').toUpperCase());
 $('save-error-text').textContent=message;$('save-error-help').hidden=!saveStructural.includes(word);$('save-error').hidden=false;
}
function clearSaveError(){$('save-error').hidden=true;$('save-error-text').textContent='';}
// What the browser can tell before uploading: the name, the size and the first bytes.
async function checkSave(file){
 if(!/\.(zip|7z|rar)$/i.test(file.name))return 'save_file';
 if(!file.size)return 'file_empty';
 if(file.size>1073741824)return 'save_limit';
 const b=new Uint8Array(await file.slice(0,8).arrayBuffer());
 const zip=b[0]===0x50&&b[1]===0x4B&&[3,5,7].includes(b[2])&&b[3]===b[2]+1;
 const rar=b[0]===0x52&&b[1]===0x61&&b[2]===0x72&&b[3]===0x21&&b[4]===0x1A&&b[5]===0x07;
 const seven=b[0]===0x37&&b[1]===0x7A&&b[2]===0xBC&&b[3]===0xAF&&b[4]===0x27&&b[5]===0x1C;
 return zip||rar||seven?'':'not_archive';
}
// An Xbox 360 game uses the same page as a Switch one, with one list for updates and DLC: the
// package itself says which it is.
const isX360=()=>games.find(g=>g.id===gameId)?.platform==='xbox360';
let games=[],revision=-1,libraryAt=0,gameId='',kind='update',contents=null,armed='',armedTimer=0,removalSerial=0,lastContent='',contentWhere='internal';
const covers=new Map(),gone=new Set();
let libraryRequest=0,libraryApplied=0,lastTransfer='';
const contentKind=()=>isX360()?kind==='save'?'x360save':'x360':kind;
const contentTarget=()=>({key:'content',base:'/api/v1/content/uploads',tag:contentKind()+':'+gameId,metadata:isX360()?{kind:contentKind(),application:gameId}:kind==='save'?{kind,application:gameId}:{kind,application:gameId,destination:contentWhere},rate:'content-rate',eta:'content-eta'});
function node(tag,className,text){const n=document.createElement(tag);if(className)n.className=className;if(text)n.textContent=text;return n;}
// Covers come with the session header, so they are fetched once into blob URLs.
async function cover(id,art){
 art.textContent=(games.find(g=>g.id===id)?.name||'?').slice(0,1);art.style.backgroundImage='';
 if(!covers.has(id))covers.set(id,api('/api/v1/library/'+id+'/cover').then(r=>r.blob()).then(b=>URL.createObjectURL(b)).catch(()=>''));
 const request=covers.get(id),url=await request;
 if(covers.get(id)!==request)return;
 if(!url){covers.delete(id);return;}
 if(url&&art.dataset.id===id){art.style.backgroundImage='url("'+url+'")';art.textContent='';}
}
function showCover(art,id){art.dataset.id=id;cover(id,art);}
async function loadLibrary(){
 if(!session||!state.library)return;libraryAt=Date.now();
 const request=++libraryRequest,token=session;
 try{
  const data=await(await api('/api/v1/library')).json();
  if(session!==token||request<libraryApplied)return;
  libraryApplied=request;
  if(data.revision!==revision){
   revision=data.revision;
   for(const url of covers.values())url.then(u=>u&&URL.revokeObjectURL(u));covers.clear();
   for(const id of gone)if(!data.games.some(g=>g.id===id))gone.delete(id);
   games=data.games;renderGames();
   if(gameId)openGame(gameId,false);
  }else{
   // Retry missing covers without recreating tiles or moving keyboard focus.
   for(const tile of Array.from($('games').children||[])){
    const art=tile.children?.[0],id=art?.dataset?.id;
    if(id&&!covers.has(id))cover(id,art);
   }
   if(gameId&&!covers.has(gameId))showCover($('game-art'),gameId);
  }
 }catch(error){if(session===token&&request>=libraryApplied)$('message').textContent=libraryReason(error);}
}
const platformName=game=>game.platform==='classic'?game.system||(pt?'Clássicos':es?'Clásicos':'Classics'):({ps2:'PlayStation 2',native:'God of War III',xbox360:'Xbox 360'})[game.platform]||'Nintendo Switch';
function say3(en,p,e){return pt?p:es?e:en;}
const pencilIcon='<svg viewBox="0 0 24 24"><path d="M4 20h4L19 9l-4-4L4 16z"/><path d="m13.5 6.5 4 4"/></svg>';
const binIcon='<svg viewBox="0 0 24 24"><path d="M4 7h16"/><path d="M10 11v6M14 11v6"/><path d="M6 7l1 13h10l1-13"/><path d="M9 7V4h6v3"/></svg>';
function toolButton(kind,label,icon){const b=node('button',kind);b.type='button';b.title=label;b.setAttribute('aria-label',label);b.innerHTML=icon;return b;}
function asButton(tile,go){
 tile.setAttribute('role','button');tile.setAttribute('tabindex','0');tile.addEventListener('click',go);
 tile.addEventListener('keydown',e=>{if(e?.target===tile&&(e.key==='Enter'||e.key===' ')){e.preventDefault?.();go();}});
}
// The first card adds games: it opens the sending page, where the console is chosen when the file does not say.
function addTile(){
 const tile=node('div','tile add'),art=node('div','art');tile.id='games-add';art.innerHTML='<svg viewBox="0 0 24 24"><path d="M12 5v14M5 12h14"/></svg>';
 tile.append(art,node('b','',say3('Add games','Adicionar jogos','Añadir juegos')),node('small','',say3('From this computer','Deste computador','Desde este ordenador')));
 asButton(tile,()=>{if(!running)setGameImportMode(false);choosePane('games');});return tile;
}
// A game's card: the card itself opens the game, and its pencil and bin sit beside it, not inside,
// so a screen reader meets three buttons rather than buttons within a button.
function gameTile(game){
 const tile=node('div','tile game'),main=node('div','tile-main'),art=node('div','art');showCover(art,game.id);
 main.append(art,node('b','',game.name),node('small','',[platformName(game),game.version].filter(Boolean).join(' · ')));
 const open=()=>{if(!batchRunning)openGame(game.id,true);};asButton(main,open);tile.append(main);
 // A click anywhere on the card, as before; the tools stop theirs.
 tile.addEventListener('click',e=>{if(e?.target!==main&&!main.contains?.(e?.target))open();});
 // The pencil opens the game's page (name, DLC and updates, saves); the bin asks before deleting.
 const tools=node('div','tile-tools'),edit=toolButton('edit',say3('Edit','Editar','Editar'),pencilIcon);
 edit.addEventListener('click',e=>{e?.stopPropagation?.();open();const panel=$('game-edit');if(panel&&gameId===game.id)panel.open=true;});tools.append(edit);
 if(game.removable){const bin=toolButton('delete',say3('Delete','Apagar','Borrar'),binIcon);bin.addEventListener('click',e=>{e?.stopPropagation?.();askDelete(game.id);});tools.append(bin);}
 tile.append(tools);return tile;
}
function renderGames(){
 const present=games.filter(g=>!gone.has(g.id));renderShelfTools(present);
 const search=shelfFold($('library-search').value);
 const shown=present.filter(g=>(!shelfPlatform||platformName(g)===shelfPlatform)&&(!search||shelfFold(g.name).includes(search)));
 $('library-filtered').hidden=!present.length||shown.length>0;$('library-filtered').textContent=shelfWords.none;
 const tiles=shown.map(gameTile);
 if(state.uploads&&!search&&!shelfPlatform)tiles.unshift(addTile());
 $('games').replaceChildren(...tiles);
 $('library-empty').hidden=present.length>0||!!state.uploads;
 renderTour();
}
let deleting='';
function askDelete(id){
 const game=games.find(g=>g.id===id);if(!game||!game.removable||libraryBusy())return;
 deleting=id;const p=game.platform;
 $('delete-title').textContent=say3('Delete '+game.name+'?','Apagar '+game.name+'?','¿Borrar '+game.name+'?');
 $('delete-what').textContent=p==='classic'?dumpWords.remove_classic:p==='ps2'?dumpWords.remove_ps2:p==='native'?dumpWords.remove_native:p==='xbox360'?dumpWords.remove_x360:
  say3('The game leaves the console. Its saves stay. This cannot be undone.','O jogo sai do console. Os saves dele ficam. Não pode ser desfeito.','El juego sale de la consola. Sus partidas se quedan. No se puede deshacer.');
 const saves=p==='switch'||p==='native'||p==='xbox360';
 $('delete-saves').textContent=saves?say3('To keep a copy of the saves on this computer too, export them first.','Para ter uma cópia dos saves neste computador também, exporte antes.','Para tener una copia de las partidas en este ordenador, expórtalas antes.'):'';
 $('delete-saves').hidden=!saves;$('delete-export').hidden=!saves;
 $('delete-yes').textContent=say3('Delete the game','Apagar o jogo','Borrar el juego');
 $('delete-export').textContent=say3('Export saves first','Exportar os saves antes','Exportar partidas antes');
 $('delete-no').textContent=say3('Cancel','Cancelar','Cancelar');
 $('delete-box').hidden=false;$('delete-no').focus?.();
}
async function deleteGame(id){
 $('delete-box').hidden=true;deleting='';
 try{const data=await(await api('/api/v1/library/'+id,{method:'DELETE'})).json();removalSerial=data.removal.serial;$('message').textContent='';await refresh();}
 catch(error){$('message').textContent=libraryReason(error);}
}
// What each button does, once: on the first visit with a library.
function renderTour(){
 let seen=true;try{seen=localStorage.getItem('arara-portal-tour')==='1';}catch{}
 $('portal-tour').hidden=seen||!session||!state.library||!$('guide').hidden;if($('portal-tour').hidden)return;
 $('tour-title').textContent=say3('How the Portal works','Como o Portal funciona','Cómo funciona el Portal');
 const items=[[say3('+ card','Card +','Tarjeta +'),say3('adds games. When the file does not say which console it is for, you choose.','adiciona jogos. Quando o arquivo não diz de qual console é, você escolhe.','añade juegos. Cuando el archivo no dice de qué consola es, eliges tú.')],
  [say3('Pencil','Lápis','Lápiz'),say3('opens the game: updates, DLC and saves.','abre o jogo: atualizações, DLCs e saves.','abre el juego: actualizaciones, DLC y partidas.')],
  [say3('Bin','Lixeira','Papelera'),say3('deletes the game, after asking. Saves stay.','apaga o jogo, depois de perguntar. Os saves ficam.','borra el juego, tras preguntar. Las partidas se quedan.')],
  [say3('System','Sistema','Sistema'),say3('shows what each emulator still needs, and takes BIOS, keys, logs and your profile.','mostra o que falta para cada emulador e recebe BIOS, chaves, logs e o seu perfil.','muestra lo que le falta a cada emulador y recibe BIOS, claves, registros y tu perfil.')]];
 $('tour-list').replaceChildren(...items.map(([name,text])=>{const li=node('li');li.append(node('b','',name+': '),text);return li;}));
 $('tour-ok').textContent=say3('Got it','Entendi','Entendido');
}
// The library's search and platform: the same as on the console's Library tab, by name and by console.
const shelfWords=pt?{search:'Buscar pelo nome',all:'Todas',none:'Nenhum jogo com esse nome nesta plataforma.'}:
 es?{search:'Buscar por nombre',all:'Todas',none:'Ningún juego con ese nombre en esta plataforma.'}:
 {search:'Search by name',all:'All',none:'No game with that name on this platform.'};
const shelfFold=text=>text.normalize('NFD').replace(/\p{M}/gu,'').toLowerCase().replace(/[^\p{L}\p{N}]+/gu,'');
let shelfPlatform='';
function renderShelfTools(present){
 const platforms=[...new Set(present.map(platformName))];
 if(shelfPlatform&&!platforms.includes(shelfPlatform))shelfPlatform='';
 $('library-tools').hidden=present.length<2;
 const nav=$('library-platforms');nav.hidden=platforms.length<2;
 nav.replaceChildren(...['',...platforms].map(name=>{
  const button=node('button','',name||shelfWords.all);button.type='button';button.setAttribute('role','tab');
  button.setAttribute('aria-selected',String(name===shelfPlatform));
  button.append(node('small','',String(name?present.filter(g=>platformName(g)===name).length:present.length)));
  button.addEventListener('click',()=>{shelfPlatform=name;renderGames();});return button;
 }));
}
$('library-search').placeholder=$('library-search').ariaLabel=shelfWords.search;
$('library-search').addEventListener('input',renderGames);
async function loadContents(){
 const id=gameId;if(!id)return;
 const platform=games.find(g=>g.id===id)?.platform;if(platform==='native')return loadNativeSaves(id);if(platform==="ps2"||platform==='classic')return;
 try{const data=await(await api('/api/v1/library/'+id+'/content')).json();if(id===gameId){contents=data.contents;renderItems();}}
 catch(error){$('message').textContent=libraryReason(error);}
}
function openGame(id,fresh){
 const game=games.find(g=>g.id===id);
 if(!game||gone.has(id)){gameId='';render();return;}
 if(fresh){gameId=id;contents=null;armed='';if(game.platform!=='ps2'&&game.platform!=='native'&&game.platform!=='classic')chooseKind('update');nativeSaves=null;$('library-note').textContent='';$('content-files').value='';$('content-picked').textContent='';
  $('save-file').value='';$('save-picked').textContent='';resetSaveFolder();clearSaveError();showSaveHelp(false);}
 $('game-name').textContent=game.name;$('game-meta').textContent=[platformName(game),game.developer===platformName(game)?'':game.developer,game.version].filter(Boolean).join(' · ');
 showCover($('game-art'),id);loadContents();if(game.platform==='classic'&&fresh)loadClassicSaves();render();
 if(fresh){$('game-edit').open=false;$('game-rename').value=game.name;$('game-edit-note').textContent='';$('game-cover-file').value='';
  $('cover-search').hidden=game.platform!=='classic';$('cover-query').value=game.name;$('cover-choices').replaceChildren();}
}
// The pencil's own part: the name and cover the library shows on the console and here.
const editWords=pt?{title:'Editar nome e capa',name:'Nome na biblioteca',save:'Salvar nome',reset_name:'Voltar ao nome original',cover:'Escolher uma capa (PNG ou JPEG)',reset_cover:'Voltar à capa original',saved:'Pronto. O console já mostra a mudança.',bad_name:'Use um nome de até 120 caracteres.',bad_picture:'Escolha uma imagem PNG ou JPEG de até 8 MB.'}:
 es?{title:'Editar nombre y portada',name:'Nombre en la biblioteca',save:'Guardar nombre',reset_name:'Volver al nombre original',cover:'Elegir una portada (PNG o JPEG)',reset_cover:'Volver a la portada original',saved:'Listo. La consola ya muestra el cambio.',bad_name:'Usa un nombre de hasta 120 caracteres.',bad_picture:'Elige una imagen PNG o JPEG de hasta 8 MB.'}:
 {title:'Edit name and cover',name:'Name in the library',save:'Save name',reset_name:'Back to the original name',cover:'Choose a cover (PNG or JPEG)',reset_cover:'Back to the original cover',saved:'Done. The console shows the change already.',bad_name:'Use a name of up to 120 characters.',bad_picture:'Choose a PNG or JPEG picture of up to 8 MB.'};
for(const [id,word] of [['game-edit-title','title'],['game-rename-label','name'],['game-rename-save','save'],['game-rename-reset','reset_name'],['game-cover-pick','cover'],['game-cover-reset','reset_cover']])$(id).textContent=editWords[word];
// Box art found by name (the classic consoles' collection): the console fetches each picture, a tap keeps it.
const coverWords=pt?{label:'Procurar capa pelo nome',find:'Procurar',none:'Nenhuma capa com esse nome. Tente menos palavras.',looking:'Procurando…',failed:'O console não conseguiu procurar agora. Ele precisa de internet.',pick:'Usar esta capa'}:
 es?{label:'Buscar portada por nombre',find:'Buscar',none:'Ninguna portada con ese nombre. Prueba con menos palabras.',looking:'Buscando…',failed:'La consola no pudo buscar ahora. Necesita internet.',pick:'Usar esta portada'}:
 {label:'Find a cover by name',find:'Find',none:'No cover with that name. Try fewer words.',looking:'Looking…',failed:'The console could not look just now. It needs the internet.',pick:'Use this cover'};
$('cover-search-label').textContent=coverWords.label;$('cover-find').textContent=coverWords.find;
async function findCovers(){
 const id=gameId,query=$('cover-query').value.trim();if(!id||!query)return;const box=$('cover-choices'),note=$('game-edit-note');
 box.replaceChildren();note.textContent=coverWords.looking;
 let names=[];
 try{names=(await(await api('/api/v1/library/'+id+'/cover-choices?q='+encodeURIComponent(query))).json()).choices||[];}
 catch{if(id===gameId)note.textContent=coverWords.failed;return;}
 if(id!==gameId)return;note.textContent=names.length?'':coverWords.none;
 box.replaceChildren(...names.map((name,n)=>{
  const tile=node('button','cover-choice');tile.type='button';tile.title=name;tile.setAttribute('aria-label',coverWords.pick+': '+name);
  const art=node('div','art');tile.append(art,node('small','',name.replace(/\.png$/,'')));
  let blob=null;
  api('/api/v1/library/'+id+'/cover-choices/picture?q='+encodeURIComponent(query)+'&n='+n).then(r=>r.blob()).then(b=>{blob=b;art.style.backgroundImage='url("'+URL.createObjectURL(b)+'")';}).catch(()=>{tile.disabled=true;});
  tile.addEventListener('click',()=>{if(blob)editGame('/cover',{method:'POST',headers:{'Content-Type':'application/octet-stream'},body:blob});});
  return tile;
 }));
}
$('cover-find').addEventListener('click',findCovers);
async function editGame(path,options){
 const id=gameId;if(!id)return;const note=$('game-edit-note');
 try{await api('/api/v1/library/'+id+path,options);note.textContent=editWords.saved;
  if(path==='/cover'){covers.delete(id);showCover($('game-art'),id);}
  await loadLibrary();
 }catch(error){note.textContent=error.message==='name'?editWords.bad_name:error.message==='picture'||error.message==='chunk'?editWords.bad_picture:reason(error);}
}
const rename=name=>editGame('/name',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({name})});
$('game-rename-save').addEventListener('click',()=>{const name=$('game-rename').value.trim();if(!name||name.length>120){$('game-edit-note').textContent=editWords.bad_name;return;}rename(name);});
$('game-rename-reset').addEventListener('click',()=>rename(''));
$('game-cover-file').addEventListener('change',()=>{const file=$('game-cover-file').files?.[0];if(!file)return;
 if(file.size>8*1024*1024||!/^image\/(png|jpeg)$/.test(file.type||'')){$('game-edit-note').textContent=editWords.bad_picture;return;}
 editGame('/cover',{method:'POST',headers:{'Content-Type':'application/octet-stream'},body:file});});
$('game-cover-reset').addEventListener('click',()=>editGame('/cover',{method:'DELETE'}));
// A classic game's saves: the core's files (battery save, memory cards) and Arara's states.
const classicWords=pt?{title:'Saves',note:'O save do jogo e os estados salvos ficam no console. Exporte uma cópia antes de apagar.',shared:'Este console guarda um memory card para todos os jogos: exportar leva o cartão inteiro, enviar aceita o .zip exportado, e apagar leva só os estados deste jogo.',
  states:n=>n===1?'1 estado salvo':n+' estados salvos',none:'Nenhum save deste jogo ainda.',loading:'Lendo os saves…',export:'Exportar saves (.zip)',remove:'Apagar saves',confirm:'Toque de novo para apagar',
  pick:'Enviar um save (.srm, .sav, .mcd…, o .zip exportado) ou códigos (.cht)',drop:'ou solte o arquivo aqui. O save atual fica guardado como .old.',sent:'Pronto. Vale na próxima vez que o jogo abrir.',cheats:n=>n===1?'1 código (ligue no menu do jogo)':n+' códigos (ligue no menu do jogo)',bad_cheats:'Esse .cht não tem nenhum código.',removed:'Saves apagados.',
  shared_put:'Este console usa um memory card para todos os jogos: envie o .zip exportado dele.',bad:'Esse arquivo não parece um save.',busy:'O console está ocupado. Tente de novo daqui a pouco.'}:
 es?{title:'Partidas',note:'La partida del juego y los estados guardados quedan en la consola. Exporta una copia antes de borrar.',shared:'Esta consola usa una tarjeta para todos los juegos: exportar lleva la tarjeta entera, enviar acepta el .zip exportado, y borrar solo los estados de este juego.',
  states:n=>n===1?'1 estado guardado':n+' estados guardados',none:'Todavía no hay partidas de este juego.',loading:'Leyendo las partidas…',export:'Exportar partidas (.zip)',remove:'Borrar partidas',confirm:'Toca otra vez para borrar',
  pick:'Enviar una partida (.srm, .sav, .mcd…, el .zip exportado) o trucos (.cht)',drop:'o suelta el archivo aquí. La actual se guarda como .old.',sent:'Listo. Vale la próxima vez que se abra el juego.',cheats:n=>n===1?'1 truco (actívalo en el menú del juego)':n+' trucos (actívalos en el menú del juego)',bad_cheats:'Ese .cht no tiene ningún truco.',removed:'Partidas borradas.',
  shared_put:'Esta consola usa una tarjeta para todos los juegos: envía su .zip exportado.',bad:'Ese archivo no parece una partida.',busy:'La consola está ocupada. Inténtalo de nuevo en un momento.'}:
 {title:'Saves',note:'The game\'s save and its save states stay on the console. Export a copy before deleting.',shared:'This console keeps one memory card for every game: exporting takes the whole card, sending takes the exported .zip, and deleting takes only this game\'s states.',
  states:n=>n===1?'1 save state':n+' save states',none:'No saves of this game yet.',loading:'Reading the saves…',export:'Export saves (.zip)',remove:'Delete saves',confirm:'Tap again to delete',
  pick:'Send a save (.srm, .sav, .mcd…, the exported .zip) or cheats (.cht)',drop:'or drop the file here. The current one is kept as .old.',sent:'Done. It counts the next time the game opens.',cheats:n=>n===1?'1 cheat (turn it on in the game\'s menu)':n+' cheats (turn them on in the game\'s menu)',bad_cheats:'That .cht has no cheats.',removed:'Saves deleted.',
  shared_put:'This console uses one memory card for every game: send its exported .zip.',bad:'That file does not look like a save.',busy:'The console is busy. Try again in a moment.'};
let classicSaves=null,classicArmed=false;
for(const [id,word] of [['classic-saves-title','title'],['classic-saves-export','export'],['classic-save-pick','pick'],['classic-save-drop','drop']])$(id).textContent=classicWords[word];
async function loadClassicSaves(){
 const id=gameId;classicSaves=null;classicArmed=false;renderClassicSaves();
 try{const data=await(await api('/api/v1/library/'+id+'/classic-saves')).json();if(id===gameId){classicSaves=data;renderClassicSaves();}}
 catch{if(id===gameId){classicSaves='failed';renderClassicSaves();}}
}
function renderClassicSaves(){
 const data=classicSaves&&typeof classicSaves==='object'?classicSaves:null;
 $('classic-saves-note').textContent=data?.shared?classicWords.shared:classicWords.note;
 const rows=(data?.files||[]).map(file=>{const row=node('li'),text=node('span');
  text.append(node('b','',file.name),node('small','',[file.modified?new Date(file.modified*1000).toLocaleString():'',file.bytes<1048576?Math.ceil(file.bytes/1024)+' KiB':size(file.bytes)].filter(Boolean).join(' · ')));row.append(text);return row;});
 if(data?.states){const row=node('li'),text=node('span');text.append(node('b','',classicWords.states(data.states)),node('small','',size(data.state_bytes||0)));row.append(text);rows.push(row);}
 if(data?.cheats){const row=node('li'),text=node('span');text.append(node('b','',classicWords.cheats(data.cheats)),node('small','','.cht'));row.append(text);rows.push(row);}
 if(!rows.length)rows.push(node('li','empty',classicSaves==='failed'?libraryWords.failed||classicWords.none:data?classicWords.none:classicWords.loading));
 $('classic-saves').replaceChildren(...rows);
 const any=!!data&&(data.files?.length||data.states);
 $('classic-saves-export').disabled=!any;$('classic-saves-delete').disabled=!any;
 $('classic-saves-delete').textContent=classicArmed?classicWords.confirm:classicWords.remove;
 $('classic-save-file').accept=data?.shared?'.zip,.cht':'';
 // Its RetroAchievements, as the game showed them the last time it was played.
 const ra=data?.achievements||[];$('classic-ra').hidden=!ra.length;
 if(ra.length){
  const got=ra.filter(a=>a.unlocked).length;
  $('classic-ra-title').textContent=say3('Achievements','Conquistas','Logros')+' · '+got+'/'+ra.length;
  $('classic-ra-note').textContent=(data.achievements_title?data.achievements_title+' · ':'')+say3('As of the last time it was played, from RetroAchievements.','Como estavam na última vez que o jogo rodou, do RetroAchievements.','Como estaban la última vez que se jugó, de RetroAchievements.');
  $('classic-ra-list').replaceChildren(...[...ra].sort((a,b)=>b.unlocked-a.unlocked).map(a=>{const row=node('li'),text=node('span');
   text.append(node('b','',a.title),node('small','',[a.description,a.unlocked?say3('unlocked','desbloqueada','desbloqueado'):a.progress,a.points+' pts'].filter(Boolean).join(' · ')));
   row.append(text,node('span','state '+(a.unlocked?'ok':''),a.unlocked?'✓':'—'));return row;}));
 }
}
$('classic-saves-export').addEventListener('click',async()=>{
 const game=games.find(g=>g.id===gameId);if(!game)return;
 try{const blob=await(await api('/api/v1/library/'+gameId+'/classic-saves/zip')).blob(),url=URL.createObjectURL(blob),link=document.createElement('a');
  link.href=url;link.download=(game.name||'saves').replace(/[^A-Za-z0-9 _-]/g,'_')+'-saves.zip';link.click();setTimeout(()=>URL.revokeObjectURL(url),60000);
 }catch(error){$('classic-saves-status').textContent=libraryReason(error);}
});
$('classic-saves-delete').addEventListener('click',async()=>{
 if(!classicArmed){classicArmed=true;renderClassicSaves();return;}
 classicArmed=false;
 try{await api('/api/v1/library/'+gameId+'/classic-saves',{method:'DELETE'});$('classic-saves-status').textContent=classicWords.removed;}
 catch(error){$('classic-saves-status').textContent=error.message==='busy'?classicWords.busy:libraryReason(error);}
 await loadClassicSaves();
});
$('classic-save-file').addEventListener('change',async()=>{
 const file=$('classic-save-file').files?.[0];if(!file)return;
 if(!file.size||file.size>32*1024*1024||!/\.[A-Za-z0-9]{1,5}$/.test(file.name)){$('classic-saves-status').textContent=classicWords.bad;return;}
 try{await api('/api/v1/library/'+gameId+'/classic-saves?name='+encodeURIComponent(file.name),{method:'POST',headers:{'Content-Type':'application/octet-stream'},body:file});
  $('classic-saves-status').textContent=classicWords.sent;}
 catch(error){$('classic-saves-status').textContent=error.message==='shared'?classicWords.shared_put:error.message==='save_name'?classicWords.bad:error.message==='cheats'?classicWords.bad_cheats:error.message==='busy'?classicWords.busy:libraryReason(error);}
 $('classic-save-file').value='';await loadClassicSaves();
});
// First steps, the portal's side of the console's assistant: what each platform needs, what is
// already there and where to send the rest. Nothing is required: each player uses some of it.
const guideWords=pt?{title:'Primeiros passos',intro:'Você só precisa do que vai jogar. Pule o resto quando quiser.',skip:'Pular por agora',open:'Primeiros passos',done:'Pronto',expand:'Ver passos',collapse:'Recolher',left:n=>n===1?'Falta 1 passo':'Faltam '+n+' passos',
 games:['Jogos','Envie jogos de Switch, PS2, Xbox 360 (ISO, XEX ou pacote) e consoles clássicos (NES, SNES, Master System, Game Gear, Mega Drive, Game Boy, Game Boy Color, Game Boy Advance, PlayStation, Dreamcast, PSP, GameCube, Wii, PC Engine, Saturn e Nintendo DS) ou conecte um pendrive no console: no Arara, abra Configurações › Gerenciador de arquivos › Adicionar uma pasta de jogos. Os jogos rodam direto do pendrive.','Adicionar jogos'],
 keys:['Nintendo Switch','Os jogos de Switch precisam das chaves (prod.keys) do seu próprio console. Envie também o firmware: alguns jogos pedem.','Enviar chaves'],
 firmware:['Nintendo Switch · firmware','As chaves já estão no console. Falta o firmware, que alguns jogos pedem.','Enviar firmware'],
 ps2:['PlayStation 2','Os jogos de PS2 precisam da BIOS do seu próprio PlayStation 2.','Enviar BIOS'],
 psx:['PlayStation','Os jogos de PlayStation precisam da BIOS do seu próprio console (scph5501.bin, scph5500.bin ou scph5502.bin). O Saturn e o PC Engine CD também pedem BIOS (envie como BIOS de console clássico); os outros clássicos não precisam de nada.','Enviar BIOS'],
 gow3:['God of War III Remastered','Não precisa de BIOS nem de chaves. Envie a pasta inteira do seu jogo, a que tem o eboot.bin.','Enviar pasta']}:
es?{title:'Primeros pasos',intro:'Solo necesitas lo que vas a jugar. Omite el resto cuando quieras.',skip:'Omitir por ahora',open:'Primeros pasos',done:'Listo',expand:'Ver pasos',collapse:'Recoger',left:n=>n===1?'Falta 1 paso':'Faltan '+n+' pasos',
 games:['Juegos','Envía juegos de Switch, PS2, Xbox 360 (ISO, XEX o paquete) y consolas clásicas (NES, SNES, Master System, Game Gear, Mega Drive, Game Boy, Game Boy Color, Game Boy Advance, PlayStation, Dreamcast, PSP, GameCube, Wii, PC Engine, Saturn y Nintendo DS) o conecta un USB a la consola: en Arara, abre Ajustes › Gestor de archivos y añade la carpeta. Los juegos funcionan directamente desde el USB.','Añadir juegos'],
 keys:['Nintendo Switch','Los juegos de Switch necesitan las claves (prod.keys) de tu propia consola. Envía también el firmware: algunos juegos lo piden.','Enviar claves'],
 firmware:['Nintendo Switch · firmware','Las claves ya están en la consola. Falta el firmware, que algunos juegos piden.','Enviar firmware'],
 ps2:['PlayStation 2','Los juegos de PS2 necesitan la BIOS de tu propia PlayStation 2.','Enviar BIOS'],
 psx:['PlayStation','Los juegos de PlayStation necesitan la BIOS de tu propia consola (scph5501.bin, scph5500.bin o scph5502.bin). Saturn y PC Engine CD también piden BIOS (envíala como BIOS de consola clásica); las demás clásicas no necesitan nada.','Enviar BIOS'],
 gow3:['God of War III Remastered','No necesita BIOS ni claves. Envía la carpeta entera de tu juego, la que tiene eboot.bin.','Enviar carpeta']}:
{title:'First steps',intro:'You only need what you are going to play. Skip the rest at any time.',skip:'Skip for now',open:'First steps',done:'Done',expand:'Show steps',collapse:'Hide steps',left:n=>n===1?'1 step left':n+' steps left',
 games:['Games','Send Switch, PS2, Xbox 360 (ISO, XEX or package) and classic console games (NES, SNES, Master System, Game Gear, Mega Drive, Game Boy, Game Boy Color, Game Boy Advance, PlayStation, Dreamcast, PSP, GameCube, Wii, PC Engine, Saturn and Nintendo DS), or plug a USB drive into the console: in Arara, open Settings › File manager and add its folder. Games run straight from the drive.','Add games'],
 keys:['Nintendo Switch','Switch games need the keys (prod.keys) from your own console. Send its firmware too: some games ask for it.','Send keys'],
 firmware:['Nintendo Switch · firmware','The keys are on the console. The firmware is missing, and some games ask for it.','Send firmware'],
 ps2:['PlayStation 2','PS2 games need the BIOS from your own PlayStation 2.','Send BIOS'],
 psx:['PlayStation','PlayStation games need the BIOS from your own console (scph5501.bin, scph5500.bin or scph5502.bin). Saturn and PC Engine CD need a BIOS too (send it as a classic console BIOS); the other classic consoles need nothing.','Send BIOS'],
 gow3:['God of War III Remastered','Needs no BIOS or keys. Send the whole folder of your game, the one with eboot.bin.','Send folder']};
let guideSkipped=false;try{guideSkipped=localStorage.getItem('arara-guide')==='skipped';}catch{}
let guideExpanded=false;try{guideExpanded=localStorage.getItem('arara-guide-open')==='1';}catch{}
function guideSteps(){
 const keys=!!state.switch_setup?.keys,firmware=!!state.switch_setup?.firmware;
 return [{id:'games',show:!!state.uploads,done:games.some(g=>g.platform!=='native'),text:guideWords.games,go:()=>{setGameImportMode(false);choosePane('games');}},
  {id:'switch',show:!!state.system_supported&&!!state.switch_setup?.known,done:keys&&firmware,text:keys&&!firmware?guideWords.firmware:guideWords.keys,go:()=>{choose(tabs,'tab-system');$(keys?'cat-firmware':'cat-keys').click();}},
  {id:'ps2',show:!!state.ps2_setup?.known&&!$('cat-ps2').hidden,done:!!state.ps2_setup?.active_bios,text:guideWords.ps2,go:()=>{choose(tabs,'tab-system');$('cat-ps2').click();}},
  {id:'psx',show:!!state.psx_setup?.known&&!$('cat-ps2').hidden,done:!!state.psx_setup?.bios,text:guideWords.psx,go:()=>{choose(tabs,'tab-system');$('cat-ps2').click();const kind=$('ps2-import-kind');kind.value='psxbios';kind.dispatchEvent(new Event('change'));}},
  {id:'gow3',show:!!state.dump?.supported,done:games.some(g=>g.platform==='native'),text:guideWords.gow3,go:()=>{setGameImportMode(false);choosePane('games');$('dump-box').scrollIntoView?.({block:'center'});}}];
}
function renderGuide(){
 // Only once the console has said what is there: steps that were never missing must not flash by.
 const known=!!session&&!!state.library&&revision>=0,steps=known?guideSteps():[],left=steps.some(s=>s.show&&!s.done),home=known&&pane==='library'&&!gameId;
 $('guide').hidden=!home||!left||guideSkipped;$('guide-open').hidden=!home||!left||!guideSkipped;
 // One at a time over the games: the guide, then the Portal's tour.
 renderTour();
 if($('guide').hidden)return;
 // A line saying how many steps are left, over the games; the steps once asked for.
 const remaining=steps.filter(s=>s.show&&!s.done).length;
 $('guide').classList.toggle('collapsed',!guideExpanded);$('guide-expand').ariaExpanded=String(guideExpanded);
 $('guide-title').textContent=guideWords.title;$('guide-intro').textContent=guideExpanded?guideWords.intro:guideWords.left(remaining);
 $('guide-expand').textContent=guideExpanded?guideWords.collapse:guideWords.expand;$('guide-skip').textContent=guideWords.skip;
 let number=0,now=true;
 for(const step of steps){
  const row=$('guide-'+step.id);row.hidden=!step.show;if(!step.show)continue;
  const part=name=>$('guide-'+step.id+'-'+name),button=part('go');
  part('n').textContent=step.done?'✓':String(number+1);number++;
  row.className=step.done?'done':now?'now':'';if(!step.done)now=false;
  part('h').textContent=step.text[0]+(step.done?' · '+guideWords.done:'');part('p').textContent=step.text[1];
  button.textContent=step.text[2];button.hidden=step.done;button.onclick=step.go;
 }
}
function expandGuide(open){guideExpanded=open;try{localStorage.setItem('arara-guide-open',open?'1':'0');}catch{}renderGuide();}
$('guide-expand').addEventListener('click',()=>expandGuide(!guideExpanded));
$('app-title').textContent=pt?'Portal do Arara':es?'Portal de Arara':'Arara Portal';
function skipGuide(skipped){guideSkipped=skipped;try{if(skipped)localStorage.setItem('arara-guide','skipped');else localStorage.removeItem('arara-guide');}catch{}renderGuide();}
$('guide-skip').addEventListener('click',()=>skipGuide(true));$('guide-open').addEventListener('click',()=>skipGuide(false));$('guide-open').textContent=guideWords.open;
function chooseKind(next){
 kind=next;armed='';const save=kind==='save';
 for(const k of ['update','dlc','save'])$('kind-'+k).ariaSelected=String(k===kind);
 $('items').hidden=save;$('content-zone').hidden=save;$('content-send').hidden=save;$('save-pane').hidden=!save;
 if(save)$('content-where').hidden=$('content-where-hint').hidden=true;
 const x360=isX360();
 $('kind-update').textContent=x360?x360Words.tab:libraryWords.update;$('kind-dlc').hidden=x360;
 $('content-files').accept=x360?'':'.nsp,.xci,.nsz,.xcz';$('content-drop').textContent=x360?x360Words.drop:words['files-drop']||'or drop them here';
 $('save-intro').textContent=x360?x360Words.intro:saveWords.intro;$('save-pc').textContent=x360?x360Words.pc:saveWords.pc;$('save-folder-zone').hidden=x360;
 if(!save)$('content-pick').textContent=x360?x360Words.pick:libraryWords['pick_'+kind];else saveTree();
 renderItems();
}
// Nothing deletes or installs while another storage job runs; the server refuses it as well.
function libraryBusy(){
 const r=state.removal||{};
 return running||contentRunning||systemRunning||dumpRunning||!!state.dump?.busy||!!state.system?.busy||!!state.transfer?.busy||!!state.content?.busy||r.phase==='pending'||r.phase==='running';
}
// The first press arms a deletion and the second, within six seconds, sends it.
function arm(key){
 if(armed===key){armed='';clearTimeout(armedTimer);return true;}
 armed=key;clearTimeout(armedTimer);armedTimer=setTimeout(()=>{armed='';renderItems();renderAmiiboItems();render();},6000);renderItems();renderAmiiboItems();render();return false;
}
async function remove(path,key,unlink){
 if(!arm(key))return;
 try{const data=await(await api('/api/v1/library/'+path,{method:'DELETE'})).json();removalSerial=data.removal.serial;if(unlink)unlinks.add(removalSerial);$('message').textContent='';await refresh();}
 catch(error){$('message').textContent=libraryReason(error);}
 renderItems();
}
// Where the console keeps each copy: its own storage, Dev storage on D:, or the folder it was read from.
const icons={
 internal:'<svg class="ico" viewBox="0 0 24 24"><rect x="4" y="4" width="16" height="16" rx="3"/><path d="M9 9h6v6H9z"/></svg>',
 developer:'<svg class="ico" viewBox="0 0 24 24"><rect x="3" y="13" width="18" height="7" rx="2"/><path d="M5 13 7.5 5h9L19 13M7 16.5h.01"/></svg>',
 external:'<svg class="ico" viewBox="0 0 24 24"><path d="M3 7a2 2 0 0 1 2-2h4l2 2h8a2 2 0 0 1 2 2v8a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2z"/></svg>',
 move:'<svg class="ico" viewBox="0 0 24 24"><path d="M7 7h11l-3-3M17 17H6l3 3"/></svg>',
 copy:'<svg class="ico" viewBox="0 0 24 24"><rect x="9" y="9" width="11" height="11" rx="2"/><path d="M15 9V6a2 2 0 0 0-2-2H6a2 2 0 0 0-2 2v7a2 2 0 0 0 2 2h3"/></svg>'};
function iconNode(tag,className,icon,text){const n=node(tag,className);n.innerHTML=icons[icon];n.append(node('span','',text));return n;}
function locationChip(item){
 if(!item.internal)return iconNode('i','loc ext','external',libraryWords.external_item);
 return item.developer?iconNode('i','loc dev','developer',libraryWords.loc_developer):iconNode('i','loc','internal',libraryWords.loc_internal);
}
// The move the console is running for this row, asked from any browser.
function movingItem(id){const r=state.removal||{};return r.content===id&&!!r.destination&&(r.phase==='pending'||r.phase==='running')?r:null;}
// Content in an external folder is copied, never moved: remember which jobs were copies.
const copies=new Set(),unlinks=new Set();
// What the console needs free before copying: the size plus the margin it keeps (the D: figure
// already leaves out the reserve for app updates).
function missingRoom(item,to){
 const c=state.content||{},free=to==='developer'?c.developer_free_bytes:c.free_bytes;
 if(typeof free!=='number')return 0; // Unknown yet: the console still checks before copying.
 const need=(item.bytes||0)+(to==='developer'?0:16*1048576);
 return need>free?need-free:0;
}
async function move(item,to){
 if(libraryBusy())return;
 $('message').textContent='';$('library-note').textContent='';
 try{const data=await(await api('/api/v1/library/'+gameId+'/content/'+item.id+'/'+to,{method:'POST'})).json();removalSerial=data.removal.serial;if(!item.internal)copies.add(removalSerial);await refresh();}
 catch(error){$('message').textContent=libraryReason(error);}
 renderItems();
}
function renderItems(){
 if(!gameId||kind==='save')return;
 const x360=isX360(),list=(contents||[]).filter(c=>x360||c.kind===kind),busy=libraryBusy(),dev=!!(state.content||{}).developer_available;
 $('items').replaceChildren(...(list.length?list.map(item=>{
  const row=node('li'),text=node('span'),meta=node('div','meta');
  meta.append(locationChip(item),node('small','',[x360?x360Words[item.kind]+(item.version?' '+item.version:''):item.version,size(item.bytes||0)].filter(Boolean).join(' · ')));
  text.append(node('b','',item.name||(x360?x360Words[item.kind]:libraryWords[kind])),meta);
  const moving=movingItem(item.id);
  if(moving){
   row.className='busy-row';
   const box=node('div','moving'),label=node('em','',libraryWords[(item.internal?'moving_to_':'copying_to_')+moving.destination]),bar=node('progress');
   label.id='move-label';label.dataset.verb=item.internal?'moving_to_':'copying_to_';bar.id='move-bar';bar.max=1;bar.value=0;box.append(label,bar);row.append(text,box);return row;
  }
  // An external item only leaves the list: its file stays in the folder.
  const actions=node('div','row-actions'),remover=node('button','danger',armed===item.id?libraryWords.confirm:libraryWords[item.internal?'remove':'unlink']);
  if(!item.internal)remover.title=libraryWords.unlink_title;
  // The console's own copy moves between volumes; one read from an external folder is copied
  // into either of them and the folder is left alone.
  const targets=x360?[]:item.internal?(item.developer||dev?[item.developer?'internal':'developer']:[]):(dev?['internal','developer']:['internal']);
  for(const to of targets){
   const words=item.internal?['to_'+to,to==='developer'?'move_dev_title':'move_internal_title']:['copy_'+to,to==='developer'?'copy_dev_title':'copy_internal_title'];
   // Checked before asking: a copy that cannot fit is never started.
   const missing=missingRoom(item,to);
   const button=iconNode('button','move'+(to==='developer'?' dev':''),item.internal?'move':'copy',libraryWords[words[0]]+(missing?' · '+libraryWords.no_room:''));
   button.title=missing?libraryWords.no_room_title.replace('{need}',size(missing)):libraryWords[words[1]];
   button.disabled=busy||missing>0;button.addEventListener('click',()=>move(item,to));actions.append(button);
  }
  remover.disabled=busy;remover.addEventListener('click',()=>remove(gameId+'/content/'+item.id,item.id,!item.internal));
  actions.append(remover);row.append(text,actions);return row;
 }):[node('li','empty',contents?x360?x360Words.none:libraryWords['none_'+kind]:'…')]));
 renderMove();
}
// The bytes copied so far, reported by the console like an install.
function renderMove(){
 const bar=$('move-bar');if(!bar)return;
 const install=state.install||{},r=state.removal||{};
 bar.value=install.total?Math.min(1,install.done/install.total):0;
 const label=$('move-label');label.textContent=libraryWords[(label.dataset.verb||'moving_to_')+r.destination]+(install.total?' · '+percent(install.done||0,install.total):'');
}
let lastBusy=false,lastMove='',lastRoom='';
const batchWords=pt?{title:'Recuperar saves de um backup',hint:'Para jogos de Switch. Selecione a pasta do backup e escolha quais jogos recuperar.',pick:'Selecionar pasta de backup',confirm:'Restaurar os jogos escolhidos e preservar uma cópia dos saves atuais.',send:'Restaurar selecionados',stop:'Parar após este jogo',none:'Nenhum save compatível com os jogos da biblioteca foi encontrado.',ready:'Pronto',done:'Restaurado',working:'Restaurando',skipped:'Não importado',complete:'Recuperação concluída.',stopped:'Recuperação interrompida. Os jogos já restaurados foram mantidos.',pending:'Conclua ou descarte a transferência pendente antes de iniciar.',selected:'selecionados',failed:'A recuperação parou. Os jogos anteriores foram mantidos.'}:es?{title:'Recuperar partidas de una copia',hint:'Selecciona la carpeta de copia y elige los juegos.',pick:'Seleccionar carpeta de copia',confirm:'Restaurar los juegos elegidos y conservar las partidas actuales.',send:'Restaurar seleccionados',stop:'Parar después de este juego',none:'No se encontraron partidas compatibles.',ready:'Listo',done:'Restaurado',working:'Restaurando',skipped:'No importado',complete:'Recuperación completada.',stopped:'Recuperación interrumpida. Se conservan los juegos restaurados.',pending:'Finaliza o descarta la transferencia pendiente.',selected:'seleccionados',failed:'La recuperación se detuvo. Se conservan los juegos anteriores.'}:{title:'Recover saves from a backup',hint:'Choose a backup folder and select the games to restore.',pick:'Choose backup folder',confirm:'Restore selected games and keep a copy of current saves.',send:'Restore selected',stop:'Stop after this game',none:'No compatible saves for library games were found.',ready:'Ready',done:'Restored',working:'Restoring',skipped:'Not imported',complete:'Recovery completed.',stopped:'Recovery stopped. Previously restored games were kept.',pending:'Finish or discard the pending transfer first.',selected:'selected',failed:'Recovery stopped. Previously restored games were kept.'};
let batchRows=[],batchRunning=false,batchStop=false;
for(const [id,key] of [['title','title'],['hint','hint'],['pick','pick'],['confirm-label','confirm'],['send','send'],['stop','stop']])$('save-batch-'+id).textContent=batchWords[key];
function batchPending(){
 const c=state.content||{};return !!c.id&&c.phase!=='complete';
}
function renderSaveBatch(){
 const count=batchRows.filter(r=>r.checked&&r.plan&&!r.done).length;
 $('save-batch-folder').disabled=batchRunning||libraryBusy();
 $('save-batch-confirm').disabled=batchRunning;
 $('save-batch-send').disabled=batchRunning||libraryBusy()||batchPending()||!state.content?.available||!count||!$('save-batch-confirm').checked;
 $('save-batch-stop').hidden=!batchRunning;$('save-batch-stop').disabled=batchStop;
 $('save-batch-review').hidden=!batchRows.length;
 $('save-batch-summary').textContent=count+' '+batchWords.selected;
}
function drawSaveBatchRows(){
 $('save-batch-list').replaceChildren(...batchRows.map(row=>{
  const label=node('label','item'),input=node('input');input.type='checkbox';input.checked=!!row.checked;
  input.disabled=batchRunning||!row.plan||!!row.done;
  input.addEventListener('change',()=>{row.checked=input.checked;$('save-batch-confirm').checked=false;renderSaveBatch();});
  const status=row.done?batchWords.done:row.working?batchWords.working:row.error?(saveWords[row.error]||batchWords.skipped):batchWords.ready;
  const info=node('span','');info.append(node('b','',row.name||row.id),node('small','',status+(row.plan?' · '+row.plan.entries.length+' '+saveFolderWords.files:'')));
  label.append(input,info);return label;
 }));
 renderSaveBatch();
}
$('save-batch-folder').addEventListener('change',()=>{
 if(batchRunning||libraryBusy())return;
 $('save-batch-confirm').checked=false;$('save-batch-progress').hidden=true;
 $('save-batch-rate').textContent=$('save-batch-eta').textContent='';
 batchRows=planSaveBatch(Array.from($('save-batch-folder').files),games.filter(g=>!gone.has(g.id))).map(row=>({...row,checked:!!row.plan}));
 $('save-batch-note').textContent=batchRows.length?'':batchWords.none;drawSaveBatchRows();
});
$('save-batch-confirm').addEventListener('change',renderSaveBatch);
$('save-batch-stop').addEventListener('click',()=>{batchStop=true;renderSaveBatch();});
$('save-batch-send').addEventListener('click',async()=>{
 if(batchRunning||libraryBusy()||!$('save-batch-confirm').checked)return;
 if(batchPending()){$('save-batch-note').textContent=batchWords.pending;return;}
 const chosen=batchRows.filter(r=>r.plan&&r.checked&&!r.done);
 if(!chosen.length||!state.content?.available)return;
 batchRunning=contentRunning=true;batchStop=stopped=false;rates=[];let completed=0;
 $('save-batch-progress').hidden=false;$('save-batch-progress').value=0;drawSaveBatchRows();render();
 try{
  for(const row of chosen){
   if(batchStop)break;
   row.working=true;$('save-batch-note').textContent=batchWords.working+': '+row.name;drawSaveBatchRows();
   const target={key:'content',base:'/api/v1/content/uploads',tag:'save:'+row.id,metadata:{kind:'save',application:row.id},rate:'save-batch-rate',eta:'save-batch-eta'};
   let attempted=false;
   try{
    const file=await packSaveFolder(row.plan),problem=await checkSave(file);
    if(problem)throw Error(problem);
    rates=[];attempted=true;await sendFile(file,file.name,target);
    row.done=true;row.checked=false;row.error='';completed++;
    $('save-batch-progress').value=completed/chosen.length;
   }catch(error){
    row.error=String(error.message||error).split(':')[0];
    // Drop only this game's refused upload, not a resumable network interruption
    // or any unrelated job. The server keeps the previous installed save.
    const job=state.content||{};
    if(attempted&&job.id&&job.error&&job.phase==='paused'&&job.tag===target.tag) {
     try{await api(target.base+'/'+job.id,{method:'DELETE'});await refresh();}catch{}
    }
    throw error;
   }finally{row.working=false;drawSaveBatchRows();}
  }
  $('save-batch-note').textContent=batchStop?batchWords.stopped:batchWords.complete;
 }catch(error){$('save-batch-note').textContent=batchWords.failed+' '+(saveWords[String(error.message||error).split(':')[0]]||libraryReason(error));}
 finally{
  batchRunning=contentRunning=false;currentXHR=null;$('save-batch-confirm').checked=false;
  try{await refresh();}catch{}drawSaveBatchRows();render();
 }
});
function renderLibrary(){
 const on=!!session&&!!state.library;
 $('library').hidden=!on||pane!=='library';if($('library').hidden)return;
 const game=gameId&&games.find(g=>g.id===gameId);
 $('library-list').hidden=!!game;$('game').hidden=!game;
 const r=state.removal||{};
 if(r.phase==='pending'||r.phase==='running')$('library-note').textContent=r.destination?libraryWords.moving:libraryWords.removing;
 renderSaveBatch();
 if(!game)return;
 const ps2=game.platform==='ps2',native=game.platform==='native',x360=game.platform==='xbox360',classic=game.platform==='classic';
 $('switch-game-tools').hidden=ps2||native||classic;$('ps2-game-tools').hidden=!ps2;$('native-game-tools').hidden=!native;
 $('classic-game-tools').hidden=!classic;if(classic)renderClassicSaves();
 $('game-remove').hidden=!game.removable;$('game-remove').disabled=libraryBusy();
 $('game-remove').textContent=armed==='game'?libraryWords.confirm:libraryWords.remove_game;
 const warning=ps2||native||x360||classic?game.removable?dumpWords[ps2?'remove_ps2':x360?'remove_x360':classic?'remove_classic':'remove_native']:x360?x360Words.external:classic?dumpWords.classic_tracks:libraryWords.external:'';
 if(warning)$('game-warning').textContent=warning;
 if(classic)return;
 $('ps2-game-cards').hidden=false;
 if(native){renderNativeSaves();return;}
 if(ps2){
  $('ps2-game-cards').disabled=$('cat-ps2').hidden||libraryBusy();
  $('ps2-game-cards').textContent=pt?'Gerenciar memory cards':es?'Gestionar tarjetas de memoria':'Manage memory cards';
  $('ps2-game-note').textContent=pt?'Os saves deste jogo ficam nos memory cards do PS2.':es?'Las partidas están en las tarjetas de memoria de PS2.':'Saves are stored on PS2 memory cards.';
  return;
 }
 const busy=libraryBusy(),content=state.content||{},s=content.phase==='complete'&&!contentRunning?{}:content;
 const install=state.install||{},installing=s.phase==='validating';
 const moveKey=(r.phase==='pending'||r.phase==='running')&&r.destination?r.content:'';
 // Free space changes as files arrive: redraw when a copy starts or stops fitting.
 const room=(contents||[]).map(i=>(missingRoom(i,'internal')?1:0)+''+(missingRoom(i,'developer')?1:0)).join();
 if(busy!==lastBusy||moveKey!==lastMove||room!==lastRoom){lastBusy=busy;lastMove=moveKey;lastRoom=room;renderItems();}else renderMove();
 // Updates and DLC choose their storage like games; a pending file keeps the one it started with.
 const pendingContent=!!content.id&&content.phase!=='complete'&&(content.tag||'')!=='save:'+gameId,dev=!!content.developer_available;
 if(pendingContent)contentWhere=content.destination==='developer'?'developer':'internal';else if(!dev)contentWhere='internal';
 const showWhere=!x360&&kind!=='save'&&(dev||contentWhere==='developer');
 $('content-where').hidden=$('content-where-hint').hidden=!showWhere;
 for(const id of ['internal','developer']){const b=$('content-where-'+id);b.ariaSelected=String(contentWhere===id);b.disabled=contentRunning||pendingContent;}
 const free=((contentWhere==='developer'?content.developer_free_bytes:content.free_bytes)||0)/1073741824;
 $('content-where-hint').className=contentWhere==='developer'?'dev':'';
 $('content-where-hint').innerHTML=libraryWords['where_'+contentWhere+'_hint'].replace('{free}',free.toFixed(1)+' GiB');
 if(!warning)$('game-warning').textContent=game.removable?libraryWords.warning:libraryWords.external;
 const active=s.id&&!['complete','validating','publishing'].includes(s.phase);
 $('content-files').disabled=contentRunning;
 $('content-send').disabled=busy||s.available===false||['ready','validating','publishing'].includes(s.phase);
 $('save-send').disabled=$('content-send').disabled;$('save-file').disabled=contentRunning;$('save-folder').disabled=contentRunning;$('save-folder-confirm').disabled=contentRunning;$('save-download').disabled=saveDownloading||contentRunning;
 $('content-pause').disabled=!active||systemRunning;$('content-discard').disabled=!active||systemRunning;
 $('content-job').textContent=(s.name?s.name+'\n':'')+(installing&&install.total?libraryWords.validating+' · '+install.done+' / '+install.total+' MiB':
  libraryWords[s.phase]||words[s.phase]||libraryWords.idle);
 $('content-progress').value=installing?(install.total?Math.min(1,install.done/install.total):0):s.length?Math.min(1,(s.received||0)/s.length):0;
 $('content-percent').textContent=installing?percent(install.done||0,install.total):percent(s.received||0,s.length);
 $('content-pause').hidden=$('content-discard').hidden=!active;$('content-panel').hidden=!s.id&&!contentRunning;
}
// Follows this page's own deletion and installs to their end, then reloads what they changed.
function followLibrary(){
 if(!state.library)return;
 const r=state.removal||{},s=state.content||{};
 if(removalSerial&&r.serial===removalSerial&&(r.phase==='complete'||r.phase==='failed')){
  removalSerial=0;
  if(r.phase==='failed'){
   $('library-note').textContent='';
   // A move keeps its own words: "content" there means it could not move, not that it could not be deleted.
   $('message').textContent=r.destination&&!['destination','missing','space','interrupted'].includes(r.error)?libraryWords.move_failed:libraryReason(Error(r.error));
  }
  else if(r.destination)$('library-note').textContent=libraryWords[(copies.has(r.serial)?'copied_':'moved_')+r.destination];
  else{
   $('library-note').textContent=r.content?libraryWords[unlinks.has(r.serial)?'unlinked':'removed']:libraryWords.removed_game;
   if(!r.content){gone.add(r.game);if(gameId===r.game)gameId='';renderGames();}
  }
  loadContents();render();
 }
 const phase=s.id+':'+s.phase;
 if(phase!==lastContent){lastContent=phase;if(s.phase==='complete'&&s.tag===contentKind()+':'+gameId)loadContents();}
 const transfer=state.transfer||{},transferPhase=transfer.id+':'+transfer.phase;
 const justCompleted=transferPhase!==lastTransfer&&transfer.phase==='complete';
 lastTransfer=transferPhase;
 if(justCompleted||(pane==='library'&&Date.now()-libraryAt>10000))loadLibrary();
}
function choosePane(next){pane=next;$('message').textContent='';if(next==='library')loadLibrary();render();}
$('library-add').addEventListener('click',()=>{if(!running)setGameImportMode(false);choosePane('games');});
$('delete-no').addEventListener('click',()=>{$('delete-box').hidden=true;deleting='';});
$('delete-yes').addEventListener('click',()=>{if(deleting)void deleteGame(deleting);});
$('delete-export').addEventListener('click',()=>{
 const id=deleting,game=games.find(g=>g.id===id);$('delete-box').hidden=true;deleting='';if(!game)return;
 openGame(id,true);if(game.platform==='switch'||game.platform==='xbox360')chooseKind('save');
 $('library-note').textContent=say3('Download the saves here, then delete the game with the button at the bottom.','Baixe os saves aqui e depois apague o jogo pelo botão no fim da página.','Descarga las partidas aquí y luego borra el juego con el botón del final.');
});
$('tour-ok').addEventListener('click',()=>{try{localStorage.setItem('arara-portal-tour','1');}catch{}$('portal-tour').hidden=true;});
// The console of a disc whose file does not say: one card each, over the field it fills.
const consoleChoices=[['ps2','PlayStation 2','PS2'],['ps1','PlayStation','PS1'],['psp','PSP',''],['x360','Xbox 360',''],['gc','GameCube',''],['wii','Wii',''],['dc','Dreamcast',''],['saturn','Sega Saturn',''],['pcecd','PC Engine CD','']];
function renderConsoleChips(){
 const box=$('console-chips');if(!box||typeof document.createElement!=='function')return;
 box.replaceChildren(...consoleChoices.map(([value,name,short])=>{
  const b=node('button','',name);b.type='button';b.setAttribute('aria-pressed',String(isoPlatform.value===value));
  if(short)b.append(node('small','',short));
  b.addEventListener('click',()=>{isoPlatform.value=value;renderConsoleChips();});return b;
 }));
}
renderConsoleChips();
 $('upload-back').addEventListener('click',()=>choosePane('library'));
// Amiibo: small files, one request each, so one bad file never stops the others. The key can be
// sent or removed from here, never read back.
const amiiboWords=pt?{
 'amiibo-tab-list':'Meus amiibos','amiibo-tab-add':'Adicionar','amiibo-tab-key':'Chave','amiibo-list-title':'Seus amiibos','amiibo-intro':'Quando um jogo pedir um amiibo, abra o menu do jogo e escolha um.',
 'amiibo-add-title':'Adicionar amiibos','amiibo-add-help':'Selecione seus arquivos .bin. Você pode enviar vários de uma vez.','amiibo-pick':'Selecionar arquivos .bin','amiibo-drop':'ou arraste-os para cá','amiibo-send':'Enviar',
 search:'Buscar amiibo',sort_up:'A–Z',sort_down:'Z–A',sort_label:'Mudar a ordem',count:n=>n+(n===1?' amiibo':' amiibos'),count_of:(n,total)=>n+' de '+total,no_match:'Nenhum amiibo corresponde à sua busca.',
 'amiibo-key-title':'Chave de amiibo (opcional)','amiibo-key-help':'O arquivo key_retail.bin permite que os jogos salvem dados nos seus amiibos. Ele fica no console e não pode ser baixado por aqui.','amiibo-key-pick':'Selecionar key_retail.bin',
 key_on:'Chave instalada: os jogos podem salvar dados nos seus amiibos.',key_off:'Sem chave: os amiibos são somente leitura.',key_send:'Enviar chave',key_replace:'Substituir chave',key_saved:'Chave instalada.',key_removed:'Chave removida.',
 none:'Ainda não há amiibos.',uploaded:'Enviado',replace:'Substituir',choose:'Selecione um ou mais arquivos .bin.',choose_key:'Selecione o arquivo key_retail.bin.',
 name:'Nome de arquivo inválido.',not_amiibo:'Não é um amiibo: deve ser um .bin de 532, 540 ou 572 bytes.',exists:'Já está no console. Substituí-lo apaga o que os jogos salvaram nele.',not_key:'Não é um key_retail.bin válido.',disk:'Não foi possível gravar no console.',missing:'Esse arquivo já não está no console.',unavailable:'Os amiibos não estão disponíveis no momento.'
}:es?{
 'amiibo-tab-list':'Mis amiibos','amiibo-tab-add':'Añadir','amiibo-tab-key':'Clave','amiibo-list-title':'Tus amiibos','amiibo-intro':'Cuando un juego pida un amiibo, abre el menú del juego y elige uno.',
 'amiibo-add-title':'Añadir amiibos','amiibo-add-help':'Selecciona tus archivos .bin. Puedes subir varios a la vez.','amiibo-pick':'Seleccionar archivos .bin','amiibo-drop':'o arrástralos aquí','amiibo-send':'Subir',
 search:'Buscar amiibo',sort_up:'A–Z',sort_down:'Z–A',sort_label:'Cambiar el orden',count:n=>n+(n===1?' amiibo':' amiibos'),count_of:(n,total)=>n+' de '+total,no_match:'Ningún amiibo coincide con tu búsqueda.',
 'amiibo-key-title':'Clave de amiibo (opcional)','amiibo-key-help':'El archivo key_retail.bin permite que los juegos guarden datos en tus amiibos. Se queda en la consola y no se puede descargar desde aquí.','amiibo-key-pick':'Seleccionar key_retail.bin',
 key_on:'Clave instalada: los juegos pueden guardar datos en tus amiibos.',key_off:'Sin clave: los amiibos son de solo lectura.',key_send:'Subir clave',key_replace:'Reemplazar clave',key_saved:'Clave instalada.',key_removed:'Clave eliminada.',
 none:'Aún no hay amiibos.',uploaded:'Subido',replace:'Reemplazar',choose:'Selecciona uno o varios archivos .bin.',choose_key:'Selecciona el archivo key_retail.bin.',
 name:'Nombre de archivo no válido.',not_amiibo:'No es un amiibo: debe ser un .bin de 532, 540 o 572 bytes.',exists:'Ya está en la consola. Reemplazarlo borra lo que los juegos guardaron en él.',not_key:'No es un key_retail.bin válido.',disk:'No se pudo escribir en la consola.',missing:'Ese archivo ya no está en la consola.',unavailable:'Los amiibos no están disponibles en este momento.'
}:{
 'amiibo-tab-list':'My amiibo','amiibo-tab-add':'Add','amiibo-tab-key':'Key','amiibo-list-title':'Your amiibo','amiibo-intro':'When a game asks for an amiibo, open the in-game menu and choose one.',
 'amiibo-add-title':'Add amiibo','amiibo-add-help':'Choose your .bin files. You can upload several at once.','amiibo-pick':'Choose .bin files','amiibo-drop':'or drop them here','amiibo-send':'Upload',
 search:'Search amiibo',sort_up:'A–Z',sort_down:'Z–A',sort_label:'Change the order',count:n=>n+' amiibo',count_of:(n,total)=>n+' of '+total,no_match:'No amiibo match your search.',
 'amiibo-key-title':'Amiibo key (optional)','amiibo-key-help':'The key_retail.bin file lets games save data on your amiibo. It stays on the console and can\'t be downloaded from here.','amiibo-key-pick':'Choose key_retail.bin',
 key_on:'Key installed: games can save data on your amiibo.',key_off:'No key: amiibo are read-only.',key_send:'Upload key',key_replace:'Replace key',key_saved:'Key installed.',key_removed:'Key removed.',
 none:'No amiibo yet.',uploaded:'Uploaded',replace:'Replace',choose:'Choose one or more .bin files.',choose_key:'Choose the key_retail.bin file.',
 name:'Invalid file name.',not_amiibo:'Not an amiibo: it must be a 532, 540 or 572 byte .bin file.',exists:'Already on the console. Replacing it erases what games saved on it.',not_key:'Not a valid key_retail.bin.',disk:'Could not write on the console.',missing:'That file is no longer on the console.',unavailable:'Amiibo are not available right now.'
};
for(const id of ['amiibo-tab-list','amiibo-tab-add','amiibo-tab-key','amiibo-intro','amiibo-add-title','amiibo-add-help','amiibo-pick','amiibo-drop','amiibo-send','amiibo-list-title','amiibo-key-title','amiibo-key-help','amiibo-key-pick'])$(id).textContent=amiiboWords[id];
$('amiibo-search').placeholder=$('amiibo-search').ariaLabel=amiiboWords.search;$('amiibo-sort').title=$('amiibo-sort').ariaLabel=amiiboWords.sort_label;
let amiiboFiles=null,amiiboKey=false,amiiboResults=[],amiiboSending=false,amiiboDescending=false;
// The list, the upload and the key are one view each; one is shown.
const amiiboPanes=[['amiibo-tab-list','amiibo-pane-list'],['amiibo-tab-add','amiibo-pane-add'],['amiibo-tab-key','amiibo-pane-key']];
for(const [button]of amiiboPanes)$(button).addEventListener('click',()=>{choose(amiiboPanes,button);armed='';$('amiibo-note').textContent='';renderAmiiboItems();render();});
choose(amiiboPanes,'amiibo-tab-list');
$('amiibo-search').addEventListener('input',renderAmiiboItems);
$('amiibo-sort').addEventListener('click',()=>{amiiboDescending=!amiiboDescending;renderAmiiboItems();});
// Case and accents don't count when searching, so "pinon" finds "Piñón".
const amiiboFold=text=>text.normalize('NFD').replace(/\p{M}/gu,'').toLowerCase();
const amiiboReason=error=>amiiboWords[error.message]||words[error.message]||words.interrupted;
const amiiboBody=file=>file.arrayBuffer().then(body=>({method:'POST',headers:{'Content-Type':'application/octet-stream'},body}));
async function loadAmiibo(){
 try{
  const data=await(await api('/api/v1/amiibo')).json(),first=!amiiboFiles;amiiboFiles=data.files;amiiboKey=data.key;
  // With nothing to manage yet, the first thing to do is adding some.
  if(first&&!amiiboFiles.length)choose(amiiboPanes,'amiibo-tab-add');
  renderAmiiboItems();render();
 }catch(error){$('amiibo-note').textContent=amiiboReason(error);}
}
function renderAmiiboItems(){
 if(!amiiboFiles)return;
 const search=amiiboFold($('amiibo-search').value.trim()),sign=amiiboDescending?-1:1;
 const shown=amiiboFiles.filter(file=>amiiboFold(file.name).includes(search)).sort((a,b)=>sign*a.name.localeCompare(b.name,undefined,{numeric:true,sensitivity:'base'}));
 $('amiibo-tools').hidden=!amiiboFiles.length;
 $('amiibo-sort').textContent=amiiboWords[amiiboDescending?'sort_down':'sort_up'];
 $('amiibo-count').textContent=!amiiboFiles.length?'':search?amiiboWords.count_of(shown.length,amiiboFiles.length):amiiboWords.count(amiiboFiles.length);
 $('amiibo-items').replaceChildren(...(shown.length?shown.map(file=>{
  const row=node('li'),text=node('span'),key='amiibo:'+file.name,button=node('button','danger',armed===key?libraryWords.confirm:libraryWords.remove);
  text.append(node('b','',file.name));
  button.addEventListener('click',()=>removeAmiibo(file.name));row.append(text,button);return row;
 }):[node('li','empty',amiiboWords[amiiboFiles.length?'no_match':'none'])]));
}
function renderAmiiboResults(){
 $('amiibo-results').replaceChildren(...amiiboResults.map(result=>{
  const row=node('li'),text=node('span');
  text.append(node('b','',result.file.name),node('small','',result.error?amiiboReason(Error(result.error)):amiiboWords.uploaded));row.append(text);
  if(result.error==='exists'){const button=node('button','danger',amiiboWords.replace);button.disabled=amiiboSending;button.addEventListener('click',()=>replaceAmiibo(result));row.append(button);}
  return row;
 }));
}
function renderAmiibo(){
 const on=!!session&&!!state.amiibo;
 if(!on||$('view-amiibo').hidden)return;
 $('amiibo-send').disabled=amiiboSending;$('amiibo-key-send').disabled=amiiboSending;
 $('amiibo-key-status').textContent=amiiboWords[amiiboKey?'key_on':'key_off'];
 $('amiibo-key-send').textContent=amiiboWords[amiiboKey?'key_replace':'key_send'];
 $('amiibo-key-remove').hidden=!amiiboKey;$('amiibo-key-remove').disabled=amiiboSending;
 $('amiibo-key-remove').textContent=armed==='amiibo-key'?libraryWords.confirm:libraryWords.remove;
}
// Refused here when it can't fit: the console would refuse it anyway, with a less useful word.
async function sendAmiibo(file,replace){
 if(file.size>4096)return 'not_amiibo';
 try{await api('/api/v1/amiibo/files?name='+encodeURIComponent(file.name)+(replace?'&replace=1':''),await amiiboBody(file));return '';}
 catch(error){return error.message;}
}
async function replaceAmiibo(result){
 if(amiiboSending)return;amiiboSending=true;renderAmiiboResults();render();
 result.error=await sendAmiibo(result.file,true);
 amiiboSending=false;renderAmiiboResults();await loadAmiibo();
}
async function removeAmiibo(name){
 if(!arm('amiibo:'+name))return;
 try{await api('/api/v1/amiibo/files?name='+encodeURIComponent(name),{method:'DELETE'});$('amiibo-note').textContent='';}
 catch(error){$('amiibo-note').textContent=amiiboReason(error);}
 await loadAmiibo();
}
$('amiibo-files').addEventListener('change',()=>picked('amiibo-picked','amiibo-files'));
$('amiibo-key-file').addEventListener('change',()=>picked('amiibo-key-picked','amiibo-key-file'));
$('amiibo-send').addEventListener('click',async()=>{
 const list=Array.from($('amiibo-files').files||[]);$('amiibo-note').textContent=list.length?'':amiiboWords.choose;
 if(!list.length||amiiboSending)return;
 amiiboSending=true;amiiboResults=[];render();
 for(const file of list){const result={file,error:await sendAmiibo(file,false)};amiiboResults.push(result);renderAmiiboResults();}
 amiiboSending=false;renderAmiiboResults();$('amiibo-files').value='';$('amiibo-picked').textContent='';await loadAmiibo();
});
$('amiibo-key-send').addEventListener('click',async()=>{
 const file=($('amiibo-key-file').files||[])[0];$('amiibo-note').textContent=file?'':amiiboWords.choose_key;
 if(!file||amiiboSending)return;
 if(file.size>4096){$('amiibo-note').textContent=amiiboWords.not_key;return;}
 amiiboSending=true;render();
 try{await api('/api/v1/amiibo/key',await amiiboBody(file));$('amiibo-note').textContent=amiiboWords.key_saved;$('amiibo-key-file').value='';$('amiibo-key-picked').textContent='';}
 catch(error){$('amiibo-note').textContent=amiiboReason(error);}
 amiiboSending=false;await loadAmiibo();
});
$('amiibo-key-remove').addEventListener('click',async()=>{
 if(!arm('amiibo-key'))return;
 try{await api('/api/v1/amiibo/key',{method:'DELETE'});$('amiibo-note').textContent=amiiboWords.key_removed;}
 catch(error){$('amiibo-note').textContent=amiiboReason(error);}
 await loadAmiibo();
});
// Nextendo: the console waits for a sign-in it can't show. Its page opens here, and the address
// that page ends on goes back to the console, which keeps the other half of the exchange.
const nxWords=pt?{
 'nx-title':'Entre na Nextendo','nx-intro':'Seu console está esperando por você. Faça estes três passos aqui, neste celular ou computador.',
 'nx-s1':'Entre e aceite','nx-s1b':'A página da Nextendo abre numa nova aba. Entre nela e aceite o Jadyx. O Jadyx nunca vê sua senha.','nx-open-label':'Abrir Nextendo',
 'nx-s2':'Copie o endereço','nx-s2b':'Depois essa aba mostra uma página de erro: é normal. Copie o endereço completo da barra de endereços; ele começa com http://127.0.0.1/callback.',
 'nx-s3':'Cole aqui','nx-label':'Endereço dessa página','nx-send':'Concluir a entrada',
 empty:'Cole o endereço primeiro.',address:'Esse não é o endereço dessa página. Copie o endereço completo, do http:// até o final.',
 state:'Esse endereço é de uma tentativa anterior. Abra a Nextendo de novo no passo 1.',none:'O console não está mais esperando. Escolha Entrar no console de novo.',
 denied:'Você não aceitou o Jadyx, então o console continua sem conta.',refused:'A Nextendo recusou a entrada. Tente de novo pelo console.',
 done:'Pronto. Olhe o console: ele entra sozinho.',unavailable:'A entrada não está disponível no momento.'
}:es?{
 'nx-title':'Inicia sesión en Nextendo','nx-intro':'Tu consola te está esperando. Haz estos tres pasos aquí, en este móvil u ordenador.',
 'nx-s1':'Inicia sesión y acepta','nx-s1b':'La página de Nextendo se abre en una pestaña nueva. Inicia sesión ahí y acepta a Jadyx. Jadyx nunca ve tu contraseña.','nx-open-label':'Abrir Nextendo',
 'nx-s2':'Copia la dirección','nx-s2b':'Después esa pestaña muestra una página de error: es normal. Copia la dirección completa de su barra de direcciones; empieza por http://127.0.0.1/callback.',
 'nx-s3':'Pégala aquí','nx-label':'Dirección de esa página','nx-send':'Terminar el inicio de sesión',
 empty:'Primero pega la dirección.',address:'Esa no es la dirección de esa página. Copia la dirección completa, desde http:// hasta el final.',
 state:'Esa dirección es de un intento anterior. Vuelve a abrir Nextendo desde el paso 1.',none:'La consola ya no está esperando. Vuelve a elegir Iniciar sesión en la consola.',
 denied:'No aceptaste a Jadyx, así que la consola sigue sin sesión.',refused:'Nextendo rechazó el inicio de sesión. Vuelve a intentarlo desde la consola.',
 done:'Listo. Mira la consola: inicia sesión sola.',unavailable:'El inicio de sesión no está disponible en este momento.'
}:{
 'nx-title':'Sign in to Nextendo','nx-intro':'Your console is waiting for you. Do these three steps here, on this phone or computer.',
 'nx-s1':'Sign in and accept','nx-s1b':'The Nextendo page opens in a new tab. Sign in there and accept Jadyx. Jadyx never sees your password.','nx-open-label':'Open Nextendo',
 'nx-s2':'Copy the address','nx-s2b':'That tab then shows an error page: that is expected. Copy the whole address from its address bar; it starts with http://127.0.0.1/callback.',
 'nx-s3':'Paste it here','nx-label':'Address of that page','nx-send':'Finish signing in',
 empty:'Paste the address first.',address:'That is not the address of that page. Copy the whole address, from http:// to the end.',
 state:'That address is from an earlier attempt. Open Nextendo again from step 1.',none:'The console is no longer waiting. Choose Sign in on the console again.',
 denied:'You did not accept Jadyx, so the console stays signed out.',refused:'Nextendo refused the sign-in. Try again from the console.',
 done:'Done. Look at the console: it signs in by itself.',unavailable:'Sign-in is not available right now.'
};
for(const id of ['nx-title','nx-intro','nx-s1','nx-s1b','nx-open-label','nx-s2','nx-s2b','nx-s3','nx-label','nx-send'])$(id).textContent=nxWords[id];
let nxUrl='',nxWaiting=false,nxDone=false,nxSending=false,nxOpened=false;
function nxNote(text,problem){$('nx-note').textContent=text;$('nx-note').className=problem?'keep':'';}
async function loadNextendo(){
 try{nxUrl=(await(await api('/api/v1/nextendo')).json()).url||'';}
 catch(error){nxUrl='';nxNote(nxWords[error.message]||words.interrupted,true);}
 renderNextendo();
}
function renderNextendo(){
 const waiting=!!session&&!!state.nextendo;
 // The console just started waiting: that is what the player came here for.
 if(waiting&&!nxWaiting){nxDone=false;nxOpened=false;nxNote('',false);$('nx-url').value='';choose(tabs,'tab-nextendo');loadNextendo();}
 if(!waiting)nxUrl='';
 nxWaiting=waiting;
 const on=!!session&&(waiting||nxDone);
 $('tab-nextendo').hidden=!on;if(!on&&!$('view-nextendo').hidden)choose(tabs,'tab-games');
 $('nx-steps').hidden=nxDone;
 $('nx-open').hidden=!nxUrl;if(nxUrl)$('nx-open').href=nxUrl;
 $('nx-url').disabled=!waiting;$('nx-send').disabled=nxSending||!waiting;
 $('nx-step-1').className=nxOpened?'done':'now';$('nx-step-2').className=$('nx-step-3').className=nxOpened?'now':'';
}
$('nx-open').addEventListener('click',()=>{nxOpened=true;renderNextendo();});
$('nx-send').addEventListener('click',async()=>{
 const url=$('nx-url').value.trim();
 if(!url){nxNote(nxWords.empty,true);return;}
 if(nxSending)return;nxSending=true;renderNextendo();
 try{
  await api('/api/v1/nextendo/callback',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({url})});
  nxDone=true;$('nx-url').value='';nxNote(nxWords.done,false);
 }catch(error){
  // A refusal ends the sign-in on the console too: say so and keep the page on it.
  if(error.message==='denied'||error.message==='refused'){nxDone=true;$('nx-url').value='';}
  nxNote(nxWords[error.message]||words.interrupted,true);
 }
 nxSending=false;renderNextendo();
});
$('game-back').addEventListener('click',()=>{gameId='';armed='';render();});
$('ps2-game-cards').addEventListener('click',()=>{
  if($('cat-ps2').hidden||games.find(g=>g.id===gameId)?.platform!=='ps2')return;
  systemPane='ps2';choose(tabs,'tab-system');render();
  void openPs2Cards('manage');
});
$('kind-update').addEventListener('click',()=>chooseKind('update'));$('kind-dlc').addEventListener('click',()=>chooseKind('dlc'));
$('kind-save').addEventListener('click',()=>chooseKind('save'));
$('save-help-toggle').addEventListener('click',()=>showSaveHelp($('save-help').hidden,false));
$('save-error-help').addEventListener('click',()=>showSaveHelp(true,true));
$('save-file').addEventListener('change',()=>{resetSaveFolder();picked('save-picked','save-file');clearSaveError();});
$('save-folder').addEventListener('change',()=>{
 saveFolderPlan=null;$('save-folder-confirm').checked=false;$('save-folder-preview').hidden=true;clearSaveError();
 $('save-file').value='';$('save-picked').textContent='';
 const files=Array.from($('save-folder').files);if(!files.length)return;
 try{saveFolderPlan=planSaveFolder(files,gameId);$('save-folder-summary').textContent=saveFolderWords.ready+': '+saveFolderPlan.root+' · '+saveFolderPlan.entries.length+' '+saveFolderWords.files+' · '+(saveFolderPlan.total/1048576).toFixed(1)+' MiB';$('save-folder-preview').hidden=false;}
 catch(error){saveError(error);}
});
// Fetched with the session header, then handed to the browser as a file.
$('save-download').addEventListener('click',async()=>{
 if(!gameId||saveDownloading)return;const id=gameId;
 saveDownloading=true;clearSaveError();$('library-note').textContent='';$('message').textContent='';render();
 try{
  const blob=await(await api('/api/v1/library/'+id+'/save')).blob(),url=URL.createObjectURL(blob),link=document.createElement('a');
  link.href=url;link.download=id.toUpperCase()+'-save.zip';document.body?.append(link);link.click();link.remove?.();
  setTimeout(()=>URL.revokeObjectURL(url),60000);$('library-note').textContent=saveWords.downloaded;
 }catch(error){saveError(error,true);}finally{saveDownloading=false;render();}
});
$('save-send').addEventListener('click',async()=>{
 if(libraryBusy()||!gameId)return;let file=$('save-file').files[0];const plan=saveFolderPlan;clearSaveError();$('library-note').textContent='';$('message').textContent='';
 if(!file&&!plan){saveError(Error('choose'));return;}
 if(plan&&(plan.title!==gameId.toUpperCase()||!$('save-folder-confirm').checked)){saveError(Error('folder_confirm'));return;}
 contentRunning=true;stopped=false;rates=[];const target=contentTarget();let attempted=false;render();
 try{
  if(plan)file=await packSaveFolder(plan);
  const problem=await checkSave(file);if(problem)throw Error(problem);
  attempted=true;await sendFile(file,file.name,target);$('library-note').textContent=saveWords.loaded;$('save-file').value='';$('save-picked').textContent='';resetSaveFolder();
 }
 catch(error){
  saveError(error);
  // A save the console refused is not resumed: it is dropped so the next file can go.
  const s=state.content||{};
  if(attempted&&s.id&&s.error&&s.phase==='paused'&&s.tag===target.tag)try{await api(target.base+'/'+s.id,{method:'DELETE'});}catch{}
 }finally{contentRunning=false;currentXHR=null;try{await refresh();}catch{}render();}
});
$('game-remove').addEventListener('click',()=>remove(gameId,'game'));
$('content-files').addEventListener('change',()=>picked('content-picked','content-files'));
for(const id of ['internal','developer'])$('content-where-'+id).addEventListener('click',()=>{if(!contentRunning){contentWhere=id;render();}});
$('content-send').addEventListener('click',async()=>{
 if(libraryBusy()||!gameId)return;const files=Array.from($('content-files').files);if(!files.length){$('message').textContent=words.choose;return;}
 contentRunning=true;stopped=false;rates=[];$('message').textContent='';$('library-note').textContent='';const target=contentTarget();render();
 try{for(const file of files){if(stopped)break;await sendFile(file,file.name,target);}await loadContents();}
 catch(error){
  $('message').textContent=libraryReason(error);
  // A package the console read and refused would be refused again: drop it so another can go.
  const s=state.content||{};
  if(s.id&&s.phase==='paused'&&s.tag===target.tag&&String(s.error||'').startsWith('x360_'))try{await api(target.base+'/'+s.id,{method:'DELETE'});}catch{}
 }finally{contentRunning=false;currentXHR=null;try{await refresh();}catch{}render();}
});
$('content-pause').addEventListener('click',()=>control('pause',contentTarget()));$('content-discard').addEventListener('click',()=>control('discard',contentTarget()));
const ps2Target=(kind=$('ps2-import-kind').value)=>({key:'content',base:'/api/v1/content/uploads',tag:kind,metadata:{kind},rate:'ps2-import-rate',eta:'ps2-import-eta'});
$('ps2-import-hint').textContent=pt?'BIOS e arquivos do sistema':es?'BIOS y archivos del sistema':'BIOS and system files';
$('ps2-kind-label').textContent=pt?'Arquivo do sistema':es?'Archivo del sistema':'System file';
$('ps2-import-pick').textContent=pt?'Selecionar arquivo':es?'Seleccionar archivo':'Choose file';
$('ps2-import-send').textContent=pt||es?'Importar':'Import';
$('ps2-import-pause').textContent=pt||es?'Pausar':'Pause';
// The options in the page's language; PlayStation 1's BIOS goes in here too, as the console says.
for(const [value,words] of Object.entries({ps2bios:['BIOS do PlayStation 2','BIOS de PlayStation 2','PlayStation 2 BIOS'],
 psxbios:['BIOS de console clássico (PS1, Saturn, PC Engine CD)','BIOS de consola clásica (PS1, Saturn, PC Engine CD)','Classic console BIOS (PS1, Saturn, PC Engine CD)'],
 ps2card:['Memory card','Tarjeta de memoria','Memory card'],ps2hdd:['Imagem de HD (.raw)','Imagen de disco duro (.raw)','HDD image (.raw)'],
 ps2usb:['Imagem de USB','Imagen USB','USB image']})){
 const option=$('ps2-import-kind').querySelector?.('option[value="'+value+'"]');if(option)option.textContent=words[pt?0:es?1:2];
}
$('ps2-import-discard').textContent=pt||es?'Descartar parcial':'Discard partial';
// PS2 on-card filesystem and EMS/PSU layout based on Ross Ridge's public-domain mymc:
// https://github.com/ps2dev/mymc (ps2mc.py, ps2mc_dir.py, ps2mc_ecc.py, ps2save.py).
// Deliberately runs in the paired browser; no Python, native executable or external service.
// Format only an entirely erased PS2 image. Geometry follows mymc's formatter.
// Shared save parser for both image-backed and directory-backed cards.
function ps2ParseSaveEntries(input){
 const fail=code=>{throw Error(code);},view=b=>new DataView(b.buffer,b.byteOffset,b.byteLength);
 const u16=(b,o)=>view(b).getUint16(o,true),u32=(b,o)=>view(b).getUint32(o,true),put16=(b,o,v)=>view(b).setUint16(o,v,true),put32=(b,o,v)=>view(b).setUint32(o,v,true);
 const name=e=>{const n=e.subarray(64,96),z=n.indexOf(0);return String.fromCharCode(...(z<0?n:n.subarray(0,z)));};
 const safe=n=>n.length>0&&n.length<=32&&n!=='.'&&n!=='..'&&!/[\x00-\x1f\x7f/\\]/.test(n);
 const dir=e=>(u16(e,0)&0x8030)===0x8020,file=e=>(u16(e,0)&0x8030)===0x8010,ceil=(n,d)=>Math.ceil(n/d);
 const setName=(e,n)=>{e.fill(0,64,512);for(let i=0;i<n.length;i++)e[64+i]=n.charCodeAt(i);};
 function parsePsu(input){
  const p=new Uint8Array(input);
  if(p.length<1536||p.length>72*1024*1024)fail('ps2_save_format');
  const d=p.slice(0,512),dot=p.subarray(512,1024),dotdot=p.subarray(1024,1536),count=u32(d,4);
  if(!dir(d)||!safe(name(d))||!dir(dot)||name(dot)!=='.'||!dir(dotdot)||name(dotdot)!=='..'||count<3||count>4096)fail('ps2_save_format');
  let at=1536;const files=[],names=new Set();
  for(let i=2;i<count;i++){
   if(at+512>p.length)fail('ps2_save_format');
   const e=p.slice(at,at+512),n=name(e),len=u32(e,4);at+=512;
   if(!file(e)||!safe(n)||names.has(n)||len>p.length-at||ceil(len,1024)*1024>p.length-at)fail('ps2_save_format');
   names.add(n);files.push({e,data:p.subarray(at,at+len)});at+=ceil(len,1024)*1024;
  }
  if(at!==p.length)fail('ps2_save_format');return {d,files};
 }
 function parseSps(input){
  const p=new Uint8Array(input);let at=17;
  if(p.length<17||p.length>72*1024*1024||String.fromCharCode(...p.subarray(0,17))!=='\x0d\0\0\0SharkPortSave')fail('ps2_save_format');
  const take=n=>{if(!Number.isSafeInteger(n)||n<0||n>p.length-at)fail('ps2_save_format');const b=p.subarray(at,at+n);at+=n;return b;};
  const word=()=>u32(take(4),0);
  word(); // SharkPort save type.
  for(let i=0;i<3;i++){const len=word();if(len>65536)fail('ps2_save_format');take(len);}
  word(); // Stored length varies between SharkPort/X-Port revisions; bound every read independently.
  function readEntry(){
   const h=take(98),hlen=u16(h,0);if(hlen<98||hlen>4096)fail('ps2_save_format');take(hlen-98);
   const nbytes=h.subarray(2,66),zero=nbytes.indexOf(0),n=String.fromCharCode(...(zero<0?nbytes:nbytes.subarray(0,zero)));
   if(!safe(n))fail('ps2_save_format');
   const mode=(u16(h,78)>>8)|((u16(h,78)&255)<<8),e=new Uint8Array(512);
   put16(e,0,mode);put32(e,4,u32(h,66));e.set(h.subarray(82,90),8);e.set(h.subarray(90,98),24);setName(e,n);
   return e;
  }
  const d=readEntry(),count=u32(d,4);if(!dir(d)||count<3||count>4096)fail('ps2_save_format');
  const files=[],names=new Set();
  for(let i=2;i<count;i++){
   const e=readEntry(),n=name(e);if(!file(e)||names.has(n))fail('ps2_save_format');
   names.add(n);files.push({e,data:take(u32(e,4))});
  }
  // mymc ignores the trailing 4-byte SharkPort checksum; do not claim verification.
  if(p.length-at!==4)fail('ps2_save_format');take(4);
  return {d,files};
 }
 const data=new Uint8Array(input);
 return data.length>=17&&String.fromCharCode(...data.subarray(0,17))==='\x0d\0\0\0SharkPortSave'?parseSps(data):parsePsu(data);
}

function ps2PrepareBlankCard(input){
 const original=new Uint8Array(input);
 const choices=[8192,16384,32768,65536];
 let clusters=choices.find(n=>original.length===n*1024||original.length===n*1056);
 if(!clusters||!original.every(n=>n===255))return original;
 const stride=original.length===clusters*1056?528:512;
 const bytes=new Uint8Array(original.length),view=b=>new DataView(b.buffer,b.byteOffset,b.byteLength);
 const u16=(b,o,n)=>view(b).setUint16(o,n,true),u32=(b,o,n)=>view(b).setUint32(o,n,true);
 const fatCount=Math.ceil((clusters-10)/256),ifcCount=Math.ceil(fatCount/256),offset=8+ifcCount+fatCount;
 const good1=clusters/8-1,good2=good1-1,usable=good2*8-offset;
 const parity=new Uint8Array(256),column=new Uint8Array(256),masks=[85,51,15,0,170,204,240];
 for(let i=1;i<256;i++)parity[i]=parity[i>>1]^(i&1);
 for(let i=0;i<256;i++)for(let j=0;j<7;j++)column[i]|=parity[i&masks[j]]<<j;
 function pageWrite(index,page){
  const at=index*stride;bytes.set(page,at);
  if(stride===528)for(let k=0;k<4;k++){
   let c=119,l=127,r=127;
   for(let i=0;i<128;i++){const n=page[k*128+i];c^=column[n];if(parity[n]){l^=~i;r^=i;}}
   bytes.set([c,l&127,r],at+512+k*3);
  }
 }
 function clusterWrite(index,b){pageWrite(index*2,b.subarray(0,512));pageWrite(index*2+1,b.subarray(512));}
 if(stride===528){
  const spare=new Uint8Array(16);for(let i=0;i<4;i++)spare.set([119,127,127],i*3);
  for(let p=0;p<clusters*2;p++)bytes.set(spare,p*stride+512);
 }
 const sb=new Uint8Array(1024);
 sb.set(Array.from('Sony PS2 Memory Card Format ',c=>c.charCodeAt(0)));sb.set(Array.from('1.2.0.0',c=>c.charCodeAt(0)),28);
 u16(sb,40,512);u16(sb,42,2);u16(sb,44,16);u16(sb,46,0xff00);u32(sb,48,clusters);u32(sb,52,offset);u32(sb,56,usable);
 u32(sb,60,0);u32(sb,64,good1);u32(sb,68,good2);
 for(let i=0;i<ifcCount;i++)u32(sb,80+4*i,8+i);
 for(let i=0;i<32;i++)u32(sb,208+4*i,0xffffffff);
 sb[336]=2;sb[337]=0x2b;clusterWrite(0,sb);
 for(let i=0;i<ifcCount;i++){
  const b=new Uint8Array(1024);b.fill(255);
  for(let j=0;j<256&&i*256+j<fatCount;j++)u32(b,j*4,8+ifcCount+i*256+j);
  clusterWrite(8+i,b);
 }
 for(let i=0;i<fatCount;i++){
  const b=new Uint8Array(1024);
  for(let j=0;j<256;j++){const n=i*256+j;u32(b,j*4,n===0||n>=usable?0xffffffff:0x7fffffff);}
  clusterWrite(8+ifcCount+i,b);
 }
 const root=new Uint8Array(1024),date=[0,0,0,0,1,1,0xd0,7];
 u16(root,0,0x8427);u32(root,4,2);root.set(date,8);root.set(date,24);root[64]=46;
 u16(root,512,0xa426);root.set(date,520);root.set(date,536);root.set([46,46],576);
 clusterWrite(offset,root);
 // MCMAN interprets the first two pages of backup block 2 as a pending
 // write journal. Our card flags use FF erasure, not zero erasure.
 // Leave the entire journal erased (including spare bytes), as mymc does.
 bytes.fill(255,good2*16*stride,(good2+1)*16*stride);
 return bytes;
}
// Same bounded static mesh/texture preview as the native PS2 save browser.
// Decode only the save's declared display icon; unsupported models are optional.
function ps2IconFilename(sys){
 if(sys.length<324||String.fromCharCode(...sys.subarray(0,4))!=='PS2D')return '';
 const raw=sys.subarray(260,324),end=raw.indexOf(0);
 if(end<=0)return '';
 const name=String.fromCharCode(...raw.subarray(0,end));
 return /^[\x20-\x7e]+$/.test(name)&&!/[\\/:<>"|?*]/.test(name)&&name!=='.'&&name!=='..'?name:'';
}
function ps2IconLoopSeconds(data){
 if(!data||data.length<40||data.length>2*1024*1024)return 0;
 const v=new DataView(data.buffer,data.byteOffset,data.byteLength),u32=p=>v.getUint32(p,true);
 const shapes=u32(4),count=u32(16),a=20+count*(8*shapes+16);
 if(u32(0)!==0x10000||shapes<2||shapes>32||!count||count>12000||count%3||a+20>data.length||u32(a)!==1||!u32(a+4)||!u32(a+16))return 0;
 const speed=v.getFloat32(a+8,true);return Number.isFinite(speed)&&speed>0?Math.min(10,Math.max(.3,u32(a+4)/(60*speed))):0;
}
function ps2RenderSaveIcon(data,phase=-1){
 const S=96;
 if(!data||data.length<40||data.length>2*1024*1024)return null;
 const v=new DataView(data.buffer,data.byteOffset,data.byteLength),u16=p=>v.getUint16(p,true),u32=p=>v.getUint32(p,true),fixed=p=>v.getInt16(p,true)/4096;
 const shapes=u32(4),type=u32(8),count=u32(16);
 if(u32(0)!==0x10000||!shapes||shapes>32||!count||count>12000||count%3)return null;
 const stride=8*shapes+16,animation=20+count*stride;
 if(animation+20>data.length)return null;
 let p=animation+20;const frames=u32(animation+16);
 if(frames>256)return null;
 const weights=new Float32Array(shapes),animate=Number.isFinite(phase)&&phase>=0&&shapes>1&&frames>0;
 const time=Math.min(1,Math.max(0,phase))*u32(animation+4);
 for(let i=0;i<frames;i++){
  if(p+8>data.length)return null;
  const shape=u32(p),keys=u32(p+4);p+=8;
  if(shape>=shapes||keys>(data.length-p)/8)return null;
  if(animate&&keys){
   let lastTime=0,lastWeight=0,value=0,found=false;
   for(let k=0;k<keys;k++){
    const t=v.getFloat32(p+k*8,true),w=v.getFloat32(p+k*8+4,true);
    if(!Number.isFinite(t)||!Number.isFinite(w)||t<lastTime||w<0||w>1.001)return null;
    if(!found&&time<=t){const f=t>lastTime?Math.min(1,Math.max(0,(time-lastTime)/(t-lastTime))):1;value=lastWeight+(w-lastWeight)*f;found=true;}
    lastTime=t;lastWeight=w;
   }
   weights[shape]=found?value:lastWeight;
  }
  p+=keys*8;
 }
 const sum=weights.reduce((a,b)=>a+b,0);
 if(!animate||sum<.00001){weights.fill(0);weights[0]=1;}
 else for(let i=0;i<shapes;i++)weights[i]/=sum;
 const texture=new Uint32Array(16384),color=c=>(0xff000000|(Math.floor((c&31)*255/31)<<16)|(Math.floor(((c>>5)&31)*255/31)<<8)|Math.floor(((c>>10)&31)*255/31))>>>0;
 if(!(type&4))texture.fill(0xffffffff);
 else if(type&8){
  if(p+4>data.length)return null;
  const bytes=u32(p);p+=4;if(!bytes||bytes%2||bytes>data.length-p)return null;
  const end=p+bytes;let out=0;
  while(p<end&&out<texture.length){
   if(p+2>end)return null;const token=u16(p);p+=2;
   const run=token>=0xff00?65536-token:token;
   if(!run||run>texture.length-out)return null;
   if(token>=0xff00){if(run>(end-p)/2)return null;for(let i=0;i<run;i++){texture[out++]=color(u16(p));p+=2;}}
   else{if(p+2>end)return null;texture.fill(color(u16(p)),out,out+run);p+=2;out+=run;}
  }
  if(out!==texture.length||p!==end)return null;
 }else{if(data.length-p<32768)return null;for(let i=0;i<texture.length;i++)texture[i]=color(u16(p+i*2));}
 const clamp=(n,a,b)=>Math.max(a,Math.min(b,n)),vertices=[];
 let minx=Infinity,miny=Infinity,maxx=-Infinity,maxy=-Infinity;
 for(let i=0;i<count;i++){
  const a=20+i*stride,n=a+8*shapes;let rx=0,ry=0,depth=0;
  for(let shape=0;shape<shapes;shape++){
   const at=a+shape*8,x=fixed(at),y=fixed(at+2),z=fixed(at+4);
   const px=x*.8660254+z*.5,pz=-x*.5+z*.8660254,py=y*.9659258-pz*.258819,pd=y*.258819+pz*.9659258;
   minx=Math.min(minx,px);maxx=Math.max(maxx,px);miny=Math.min(miny,py);maxy=Math.max(maxy,py);
   rx+=px*weights[shape];ry+=py*weights[shape];depth+=pd*weights[shape];
  }
  vertices.push({x:rx,y:ry,z:depth,u:fixed(n+8),v:fixed(n+10),light:clamp(.75+.25*(fixed(n)*.25-fixed(n+2)*.5+fixed(n+4)*.7),.45,1)});
 }
 const extent=Math.max(maxx-minx,maxy-miny);if(extent<.0001)return null;
 const scale=(S-12)/extent;for(const a of vertices){a.x=(a.x-(minx+maxx)/2)*scale+S/2;a.y=(a.y-(miny+maxy)/2)*scale+S/2;}
 const pixels=new Uint8ClampedArray(S*S*4),depth=new Float32Array(S*S);depth.fill(-1e9);
 const edge=(a,b,x,y)=>(x-a.x)*(b.y-a.y)-(y-a.y)*(b.x-a.x);
 let budget=3000000,drawn=false;
 for(let i=0;i<count;i+=3){
  const a=vertices[i],b=vertices[i+1],c=vertices[i+2],area=edge(a,b,c.x,c.y);if(Math.abs(area)<.001)continue;
  const x0=clamp(Math.floor(Math.min(a.x,b.x,c.x)),0,S-1),x1=clamp(Math.ceil(Math.max(a.x,b.x,c.x)),0,S-1);
  const y0=clamp(Math.floor(Math.min(a.y,b.y,c.y)),0,S-1),y1=clamp(Math.ceil(Math.max(a.y,b.y,c.y)),0,S-1);
  budget-=(x1-x0+1)*(y1-y0+1);if(budget<0)return null;
  for(let y=y0;y<=y1;y++)for(let x=x0;x<=x1;x++){
   const wa=edge(b,c,x+.5,y+.5)/area,wb=edge(c,a,x+.5,y+.5)/area,wc=1-wa-wb;
   if(wa<0||wb<0||wc<0)continue;
   const z=wa*a.z+wb*b.z+wc*c.z,j=y*S+x;if(z<=depth[j])continue;
   const u=clamp(Math.trunc((wa*a.u+wb*b.u+wc*c.u)*127),0,127),w=clamp(Math.trunc((wa*a.v+wb*b.v+wc*c.v)*127),0,127);
   const color=texture[w*128+u],light=wa*a.light+wb*b.light+wc*c.light,at=j*4;
   pixels[at]=Math.floor(((color>>16)&255)*light);pixels[at+1]=Math.floor(((color>>8)&255)*light);pixels[at+2]=Math.floor((color&255)*light);pixels[at+3]=255;depth[j]=z;drawn=true;
  }
 }
 return drawn?pixels:null;
}
function ps2CardEditor(input) {
 const fail=code=>{throw Error(code);};
 const bytes=ps2PrepareBlankCard(input).slice(), view=b=>new DataView(b.buffer,b.byteOffset,b.byteLength);
 const u16=(b,o)=>view(b).getUint16(o,true),u32=(b,o)=>view(b).getUint32(o,true);
 const put16=(b,o,v)=>view(b).setUint16(o,v,true),put32=(b,o,v)=>view(b).setUint32(o,v,true);
 const end=0xffffffff,free=0x7fffffff,used=0x80000000;
 const name=e=>{const n=e.subarray(64,96),z=n.indexOf(0);return String.fromCharCode(...(z<0?n:n.subarray(0,z)));};
 const safe=n=>n.length>0&&n.length<=32&&n!=='.'&&n!=='..'&&!/[\x00-\x1f\x7f/\\]/.test(n);
 const dir=e=>(u16(e,0)&0x8030)===0x8020, file=e=>(u16(e,0)&0x8030)===0x8010;
 const exists=e=>!!(u16(e,0)&0x8000),ceil=(n,d)=>Math.ceil(n/d);
 const setName=(e,n)=>{e.fill(0,64,512);for(let i=0;i<n.length;i++)e[64+i]=n.charCodeAt(i);};
 if(bytes.length<8388608||String.fromCharCode(...bytes.subarray(0,28))!=='Sony PS2 Memory Card Format ')fail('ps2_card_format');
 const clusters=u32(bytes,48),offset=u32(bytes,52),limit=u32(bytes,56),root=u32(bytes,60);
 const erase=u16(bytes,44),good=Math.min(u32(bytes,64),u32(bytes,68)),usable=Math.min(limit,good*erase/2-offset);
 const stride=bytes.length===clusters*1056?528:bytes.length===clusters*1024?512:0;
 if(!stride||![8192,16384,32768,65536].includes(clusters)||u16(bytes,40)!==512||u16(bytes,42)!==2||
    !erase||erase%2||offset<2||!Number.isInteger(usable)||usable<1||limit>clusters-offset||root!==0)fail('ps2_card_format');
 for(let i=0;i<32;i++)if(u32(bytes,208+4*i)!==end)fail('ps2_card_badblocks');
 const parity=new Uint8Array(256),columns=new Uint8Array(256),masks=[0x55,0x33,0x0f,0,0xaa,0xcc,0xf0];
 for(let i=1;i<256;i++)parity[i]=parity[i>>1]^(i&1);
 for(let i=0;i<256;i++)for(let j=0;j<7;j++)columns[i]|=parity[i&masks[j]]<<j;
 function ecc(page,chunk){
  let c=0x77,l=0x7f,r=0x7f;
  for(let i=0;i<128;i++){const n=page[chunk*128+i];c^=columns[n];if(parity[n]){l^=~i;r^=i;}}
  return [c,l&0x7f,r];
 }
 function readCluster(n){
  if(!Number.isInteger(n)||n<0||n>=clusters)fail('ps2_card_fat');
  const out=new Uint8Array(1024);
  for(let p=0;p<2;p++){
   const at=(n*2+p)*stride,page=bytes.subarray(at,at+512);
   if(stride===528)for(let k=0;k<4;k++){const v=ecc(page,k);for(let j=0;j<3;j++)if(v[j]!==bytes[at+512+k*3+j])fail('ps2_card_ecc');}
   out.set(page,p*512);
  }
  return out;
 }
 function writeCluster(n,data){
  if(n<0||n>=clusters||data.length!==1024)fail('ps2_card_fat');
  for(let p=0;p<2;p++){
   const at=(n*2+p)*stride,page=data.subarray(p*512,p*512+512);bytes.set(page,at);
   if(stride===528){for(let k=0;k<4;k++)bytes.set(ecc(page,k),at+512+k*3);bytes.fill(0,at+524,at+528);}
  }
 }
 const fat=[],fatPhysical=[],indirect=new Map(),metadata=new Set([0]);
 for(let i=0;i<ceil(usable,256);i++){
  const index=Math.floor(i/256);
  if(!indirect.has(index)){
   const p=u32(bytes,80+index*4);if(!p||p>=offset||metadata.has(p))fail('ps2_card_fat');
   metadata.add(p);indirect.set(index,readCluster(p));
  }
  const p=u32(indirect.get(index),(i%256)*4);if(!p||p>=offset||metadata.has(p))fail('ps2_card_fat');
  metadata.add(p);fatPhysical.push(p);fat.push(readCluster(p));
 }
 const dirty=new Set();
 function get(n){if(n<0||n>=usable)fail('ps2_card_fat');return u32(fat[n>>8],(n&255)*4);}
 function set(n,value){if(n<0||n>=usable)fail('ps2_card_fat');put32(fat[n>>8],(n&255)*4,value);dirty.add(n>>8);}
 function chain(start,count){
  if(!Number.isSafeInteger(count)||count<0||count>usable)fail('ps2_card_fat');
  if(!count){if(start!==end)fail('ps2_card_fat');return [];}
  const list=[],seen=new Set();let n=start;
  for(let i=0;i<count;i++){
   if(n>=usable||seen.has(n))fail('ps2_card_fat');seen.add(n);list.push(n);
   const next=get(n);if(i===count-1){if(next!==end)fail('ps2_card_fat');}
   else {if(next===end||!(next&used))fail('ps2_card_fat');n=next&free;}
  }
  return list;
 }
 function readData(list,length){
  const out=new Uint8Array(length);
  for(let i=0;i<list.length;i++)out.set(readCluster(offset+list[i]).subarray(0,Math.min(1024,length-i*1024)),i*1024);
  return out;
 }
 const entry=(data,i)=>data.subarray(i*512,(i+1)*512);
 const rootFirst=readCluster(offset);let rootCount=u32(rootFirst,4);
 if(rootCount<2||rootCount>4096)fail('ps2_card_fat');
 let rootChain=chain(0,ceil(rootCount,2)),rootData=readData(rootChain,rootCount*512);
 const owners=new Set();
 function claim(list){for(const n of list){if(owners.has(n))fail('ps2_card_fat');owners.add(n);}}
 function inspectDirectory(data,count,first,depth){
  if(depth>16||count<2||count>4096||!dir(entry(data,0))||name(entry(data,0))!=='.'||!dir(entry(data,1))||name(entry(data,1))!=='..')fail('ps2_card_fat');
  const names=new Set();
  for(let i=2;i<count;i++){
   const e=entry(data,i);if(!exists(e))continue;
   const n=name(e);if(!safe(n)||names.has(n))fail('ps2_card_fat');names.add(n);
   const len=u32(e,4),start=u32(e,16);
   if(dir(e)){
    if(len<2||len>4096)fail('ps2_card_fat');
    const list=chain(start,ceil(len,2));claim(list);inspectDirectory(readData(list,len*512),len,start,depth+1);
   }else if(file(e)){const list=chain(start,ceil(len,1024));claim(list);}
   else fail('ps2_card_fat');
  }
 }
 claim(rootChain);inspectDirectory(rootData,rootCount,0,0);
 function allocate(n){
  const list=[];for(let i=1;i<usable&&list.length<n;i++)if(get(i)===free&&!owners.has(i))list.push(i);
  if(list.length!==n)fail('ps2_card_full');
  for(let i=0;i<list.length;i++){set(list[i],i+1<list.length?(list[i+1]|used)>>>0:end);owners.add(list[i]);}
  return list;
 }
 function writeData(list,data){
  for(let i=0;i<list.length;i++){const b=new Uint8Array(1024);b.set(data.subarray(i*1024,(i+1)*1024));writeCluster(offset+list[i],b);}
 }
 function dotEntry(base,n,cluster,index,count){
  // Only the root's ".." is hidden. In a save's folder a hidden one is left out of what the game
  // lists, and games that skip the first two names then report a corrupted card.
  const e=base.slice();put16(e,0,0x8427);put32(e,4,count);put32(e,16,cluster);put32(e,20,index);setName(e,n);return e;
 }
 function list(){
  const result=[];for(let i=2;i<rootData.length/512;i++){const e=entry(rootData,i);if(dir(e))result.push(name(e));}return result;
 }
 function space(){
  let available=0;for(let i=1;i<usable;i++)if(get(i)===free&&!owners.has(i))available++;
  return {free:available*1024,total:usable*1024};
 }
 function details(previews=false){
  const records=[];let previewBudget=24,animationBudget=4*1024*1024;
  for(let i=2;i<rootCount;i++){
   const d=entry(rootData,i);if(!dir(d))continue;
   const id=name(d),count=u32(d,4),data=readData(chain(u32(d,16),ceil(count,2)),count*512);
   let title='',size=ceil(count,2)*1024,files=0,displayIcon='';
   for(let j=2;j<count;j++){
    const e=entry(data,j);if(!exists(e))continue;
    if(!file(e))continue;
    const len=u32(e,4);size+=ceil(len,1024)*1024;files++;
    if(name(e).toLowerCase()!=='icon.sys'||len<260||len>4096)continue;
    const icon=readData(chain(u32(e,16),ceil(len,1024)),len);
    if(String.fromCharCode(...icon.subarray(0,4))!=='PS2D')continue;
    displayIcon=ps2IconFilename(icon);
    // icon.sys: 192-byte header, 68-byte Shift-JIS title.
    const raw=icon.subarray(192,260),zero=raw.indexOf(0),line=raw.subarray(0,zero<0?raw.length:zero);
    try{title=new TextDecoder('shift_jis',{fatal:true}).decode(line).replace(/[\u0000-\u001f\u007f\u202a-\u202e\u2066-\u2069]/g,' ').replace(/\s+/g,' ').trim();}
    catch{title='';}
   }
   const date=d.subarray(24,32),year=u16(date,6),month=date[5],day=date[4];
   let modified='';
   if(year>=1999&&year<=2100&&month>=1&&month<=12&&day>=1&&day<=31&&date[1]<60&&date[2]<60&&date[3]<24){
    const dt=new Date(Date.UTC(year,month-1,day,date[3],date[2],date[1]));
    if(dt.getUTCMonth()===month-1&&dt.getUTCDate()===day)modified=dt.toISOString().slice(0,10);
   }
   const record={id,title:title||id,bytes:size,files,modified};
   if(previews&&displayIcon&&previewBudget>0){
    for(let j=2;j<count;j++){
     const e=entry(data,j),len=u32(e,4);
     if(!file(e)||name(e)!==displayIcon||!len||len>2*1024*1024)continue;
     --previewBudget;try{const model=readData(chain(u32(e,16),ceil(len,1024)),len);record.preview=ps2RenderSaveIcon(model);if(record.preview&&model.length<=animationBudget&&ps2IconLoopSeconds(model)>0){animationBudget-=model.length;record.animationModel=model;}}catch{}break;
    }
   }
   records.push(record);
  }
  return records.sort((a,b)=>a.title.localeCompare(b.title)||a.id.localeCompare(b.id));
 }
 function exportPsu(n){
  let d;for(let i=2;i<rootData.length/512;i++){const e=entry(rootData,i);if(dir(e)&&name(e)===n)d=e.slice();}
  if(!d)fail('ps2_save_format');
  const count=u32(d,4),data=readData(chain(u32(d,16),ceil(count,2)),count*512),parts=[d,dotEntry(d,'.',0,0,0),dotEntry(d,'..',0,0,0)];
  let total=1536,files=0;
  for(let i=2;i<count;i++){
   const e=entry(data,i);if(!exists(e))continue;
   if(!file(e))fail('ps2_save_format');
   const len=u32(e,4),padded=ceil(len,1024)*1024,b=new Uint8Array(padded);
   b.set(readData(chain(u32(e,16),ceil(len,1024)),len));parts.push(e,b);total+=512+padded;files++;
  }
  if(!files||total>72*1024*1024)fail('ps2_save_format');
  put32(d,4,files+2);const result=new Uint8Array(total);let at=0;for(const p of parts){result.set(p,at);at+=p.length;}return result;
 }
 function importPsu(input){
  const {d,files}=ps2ParseSaveEntries(input);
  return importTree({e:d,children:files});
 }
 function importTree(tree){
  // Do not modify a card awaiting MCMAN recovery. In particular, an old
  // portal-formatted card may have zero-filled journal pages.
  const journal=u32(bytes,68),page=journal*erase*stride;
  const erased=(value)=>value===end||((bytes[337]&0x10)!==0&&value===0);
  if(journal>=clusters*2/erase||page+2*stride>bytes.length||
     !erased(u32(bytes,page))||!erased(u32(bytes,page+stride)))fail('ps2_card_journal');
  const d=tree.e.slice(),n=name(d);
  function measure(node,depth){
   if(depth>10||!safe(name(node.e)))fail('ps2_save_format');
   if(file(node.e)&&node.data instanceof Uint8Array)return ceil(node.data.length,1024);
   if(!dir(node.e)||!Array.isArray(node.children)||node.children.length>4094)fail('ps2_save_format');
   const names=new Set();let needed=ceil(node.children.length+2,2);
   for(const child of node.children){const key=name(child.e).toLowerCase();if(names.has(key))fail('ps2_save_format');names.add(key);needed+=measure(child,depth+1);}
   return needed;
  }
  const treeClusters=measure(tree,0);
  let slot=-1;
  for(let i=2;i<rootCount;i++){
   const e=entry(rootData,i);
   if(exists(e)&&name(e).toLowerCase()===n.toLowerCase())fail('ps2_save_exists');
   if(!exists(e)&&slot===-1)slot=i;
  }
  const newCount=slot<0?rootCount+1:rootCount;
  if(newCount>4096)fail('ps2_card_full');if(slot<0)slot=rootCount;
  // Preflight all allocations before changing the copy.
  const needed=ceil(newCount,2)-rootChain.length+treeClusters;
  let available=0;for(let i=1;i<usable;i++)if(get(i)===free&&!owners.has(i))available++;
  if(needed>available)fail('ps2_card_full');
  if(ceil(newCount,2)>rootChain.length){const extra=allocate(1);set(rootChain[rootChain.length-1],(extra[0]|used)>>>0);rootChain=rootChain.concat(extra);}
  function store(node,parent,position,parentParent,parentPosition){
   const e=node.e.slice();
   if(file(e)){
    const list=allocate(ceil(node.data.length,1024));
    put32(e,4,node.data.length);put32(e,16,list.length?list[0]:end);put32(e,20,0);writeData(list,node.data);return e;
   }
   const count=node.children.length+2,list=allocate(ceil(count,2)),directory=new Uint8Array(count*512);
   put32(e,4,count);put32(e,16,list[0]);put32(e,20,0);
   directory.set(dotEntry(e,'.',parent,position,0),0);
   directory.set(dotEntry(e,'..',parentParent,parentPosition,0),512);
   for(let i=0;i<node.children.length;i++)directory.set(store(node.children[i],list[0],i+2,parent,position),(i+2)*512);
   writeData(list,directory);return e;
  }
  d.set(store(tree,0,slot,0,0));
  const updated=new Uint8Array(newCount*512);updated.set(rootData);updated.set(d,slot*512);put32(updated,4,newCount);writeData(rootChain,updated);
  // Saves an earlier version of this page imported have the hidden entry: mend them along the way.
  for(let i=2;i<newCount;i++){
   const e=entry(updated,i);if(!exists(e)||!dir(e))continue;
   const at=offset+u32(e,16),first=readCluster(at);
   if(u16(first,512)===0xa426){put16(first,512,0x8427);writeCluster(at,first);}
  }
  for(const i of dirty)writeCluster(fatPhysical[i],fat[i]);
  rootData=updated;rootCount=newCount;
  // Return a snapshot, never the caller's input. Reopen before publication.
  return {bytes:bytes.slice(),name:n};
 }
 function exportSave(n){
  const rootEntry=Array.from({length:rootCount-2},(_,i)=>entry(rootData,i+2)).find(e=>dir(e)&&name(e)===n);
  if(!rootEntry)fail('ps2_save_format');
  const count=u32(rootEntry,4),data=readData(chain(u32(rootEntry,16),ceil(count,2)),count*512);
  let nested=false;for(let i=2;i<count;i++)if(dir(entry(data,i)))nested=true;
  if(!nested)return {bytes:exportPsu(n),extension:'.psu'};
  const entries=new Map(),decoder=new TextDecoder('utf-8',{fatal:true,ignoreBOM:true}),encoder=new TextEncoder();
  function hostName(e){
   const bytes=e.subarray(64,96),z=bytes.indexOf(0);
   if(z<=0)fail('ps2_filename_encoding');
   const raw=bytes.subarray(0,z);let value;
   try{value=decoder.decode(raw);}catch{fail('ps2_filename_encoding');}
   const check=encoder.encode(value);
   if(check.length!==raw.length||check.some((x,i)=>x!==raw[i])||value==='.'||value==='..'||/[\x00-\x1f\x7f\/\\:%|?"<>*]/.test(value)||/[. ]$/.test(value)||/^_pcsx2_/i.test(value)||/^(CON|PRN|AUX|NUL|COM[0-9]|LPT[0-9])(?:\.|$)/i.test(value)||/\.part$/i.test(value))fail('ps2_filename_encoding');
   return value;
  }
  function add(path,data,directory=false){
   if(entries.size>=4096||path.length>512||path.split('/').length>12)fail('ps2_card_full');
   const key=path.replace(/\/$/,'').toLowerCase();
   if([...entries.keys()].some(p=>p.replace(/\/$/,'').toLowerCase()===key))fail('ps2_save_format');
   entries.set(path,{data,directory});
  }
  function copyTree(d,path,depth){
   if(depth>10)fail('ps2_save_format');
   add(path+'/',new Uint8Array(0),true);
   add(path+'/_pcsx2_meta_directory',d.slice());
   const count=u32(d,4),data=readData(chain(u32(d,16),ceil(count,2)),count*512);
   for(let i=2;i<count;i++){
    const e=entry(data,i);if(!exists(e))continue;
    const child=hostName(e);
    if(dir(e))copyTree(e,path+'/'+child,depth+1);
    else if(file(e)){const len=u32(e,4);add(path+'/'+child,readData(chain(u32(e,16),ceil(len,1024)),len));add(path+'/_pcsx2_meta/'+child,e.slice());}
    else fail('ps2_save_format');
   }
  }
  // Use a standard folder superblock of the source card's capacity.
  const marker=ps2PrepareBlankCard(new Uint8Array(clusters*1024).fill(255)).slice(0,8192);
  add('_pcsx2_superblock',marker);copyTree(rootEntry,hostName(rootEntry),0);
  return {bytes:ps2BuildStoredZip(entries),extension:'.ps2.zip'};
 }
 function deleteSave(n){
  let selected;
  for(let i=2;i<rootCount;i++){const e=entry(rootData,i);if(dir(e)&&name(e)===n)selected=e;}
  if(!selected)fail('ps2_save_format');
  // Inspect all allocated chains first. The constructor has already checked
  // ownership across every root; no mutation happens until this walk succeeds.
  const released=new Set();
  function collect(e,depth){
   if(depth>16)fail('ps2_card_fat');
   const len=u32(e,4),isDir=dir(e);
   if(!isDir&&!file(e))fail('ps2_card_fat');
   const nodes=chain(u32(e,16),ceil(len,isDir?2:1024));
   for(const k of nodes){if(!owners.has(k)||released.has(k)||rootChain.includes(k))fail('ps2_card_fat');released.add(k);}
   if(isDir){
    const data=readData(nodes,len*512);
    for(let i=2;i<len;i++){const child=entry(data,i);if(exists(child))collect(child,depth+1);}
   }
  }
  collect(selected,0);
  // Keep the root directory's length and allocation stable; its vacant
  // entry is reused by importTree. Free only clusters belonging to this save.
  put16(selected,0,u16(selected,0)&0x7fff);
  for(const k of released){set(k,free);owners.delete(k);}
  writeData(rootChain,rootData);
  for(const i of dirty)writeCluster(fatPhysical[i],fat[i]);
  return {bytes:bytes.slice(),name:n};
 }
 return {list,details,space,exportPsu,exportSave,importPsu,importTree,deleteSave};
}
// Save codecs based on mymc (Ross Ridge) and Haruhiko Okumura's LZARI.
// All decoded sizes are bounded by the maximum supported PS2 card.
function ps2SaveCrc32(bytes,zeroStart=-1,zeroEnd=-1){
 let crc=0xffffffff;
 for(let i=0;i<bytes.length;i++){
  crc^=i>=zeroStart&&i<zeroEnd?0:bytes[i];
  for(let bit=0;bit<8;bit++)crc=(crc>>>1)^((crc&1)?0xedb88320:0);
 }
 return (crc^0xffffffff)>>>0;
}
function ps2LzariDecode(src,length){
 const bad=()=>{throw Error('ps2_save_format');};
 if(!Number.isSafeInteger(length)||length<=0||length>72*1024*1024||!src.length)bad();
 const N=314,Q1=32768,Q2=65536,Q3=98304,Q4=131072;
 const freq=new Uint32Array(N+1),cum=new Uint32Array(N+1),symbols=new Uint16Array(N+1);
 for(let i=1;i<=N;i++){freq[i]=1;symbols[i]=i-1;}
 for(let i=N;i>0;i--)cum[i-1]=cum[i]+freq[i];
 const positions=new Uint32Array(4097);
 for(let i=4096;i>0;i--)positions[i-1]=positions[i]+Math.floor(10000/(200+i));
 let bit=0,low=0,high=Q4,code=0;
 const next=()=>{if(bit>=src.length*8+32)bad();const n=bit<src.length*8?(src[bit>>3]>>(7-(bit&7)))&1:0;bit++;return n;};
 for(let i=0;i<17;i++)code=code*2+next();
 function decode(table){
  const range=high-low,total=table[0];
  if(range<=0||code<low||code>=high||!total)bad();
  const scaled=Math.floor(((code-low+1)*total-1)/range);
  let lo=1,hi=table.length-1;
  while(lo<hi){const mid=(lo+hi)>>1;if(table[mid]<=scaled)hi=mid;else lo=mid+1;}
  const symbol=lo;
  high=low+Math.floor(table[symbol-1]*range/total);
  low+=Math.floor(table[symbol]*range/total);
  for(;;){
   if(high<=Q2){}
   else if(low>=Q2){low-=Q2;high-=Q2;code-=Q2;}
   else if(low>=Q1&&high<=Q3){low-=Q1;high-=Q1;code-=Q1;}
   else break;
   low*=2;high*=2;code=code*2+next();
  }
  return symbol;
 }
 function update(s){
  if(cum[0]>=Q1-1){cum[N]=0;for(let i=N;i>0;i--){freq[i]=(freq[i]+1)>>1;cum[i-1]=cum[i]+freq[i];}}
  let n=s;while(n>1&&freq[n-1]===freq[s])n--;
  if(n!==s){const tmp=symbols[n];symbols[n]=symbols[s];symbols[s]=tmp;}
  freq[n]++;for(let i=0;i<n;i++)cum[i]++;
 }
 const out=new Uint8Array(length),history=new Uint8Array(4096);
 let h=4036,at=0;history.fill(32,0,h);
 const emit=n=>{out[at++]=n;history[h]=n;h=(h+1)&4095;};
 while(at<length){
  const s=decode(cum),ch=symbols[s];update(s);
  if(ch<256)emit(ch);
  else{const pos=decode(positions)-1,len=ch-256+3,base=(h-pos-1)&4095;if(len>length-at)bad();for(let i=0;i<len;i++)emit(history[(base+i)&4095]);}
 }
 return out;
}
function ps2MaxToPsuParts(input){
 const p=new Uint8Array(input),v=new DataView(p.buffer,p.byteOffset,p.byteLength),bad=()=>{throw Error('ps2_save_format');};
 if(p.length<93||String.fromCharCode(...p.subarray(0,12))!=='Ps2PowerSave')bad();
 const crc=v.getUint32(12,true),clen=v.getUint32(80,true),count=v.getUint32(84,true),length=v.getUint32(88,true);
 if(!count||count>4094||!length||length>72*1024*1024||(clen!==length&&clen!==p.length-92+4))bad();
 // A zero checksum is tolerated for old saves that did not supply one.
 if(crc!==0&&ps2SaveCrc32(p,12,16)!==crc)bad();
 const unpacked=ps2LzariDecode(p.subarray(92),length),files=[];let at=0;
 const name=b=>{const i=b.indexOf(0);return b.subarray(0,i<0?b.length:i);};
 for(let i=0;i<count;i++){
  if(at+36>length)bad();
  const n=new DataView(unpacked.buffer).getUint32(at,true),filename=name(unpacked.subarray(at+4,at+36));at+=36;
  if(n>length-at)bad();files.push({name:filename,mode:0x8417,data:unpacked.subarray(at,at+n)});
  at=Math.ceil((at+n+8)/16)*16-8;if(at>length)bad();
 }
 if(at!==length)bad();
 return {name:name(p.subarray(16,48)),mode:0x8427,files};
}
async function ps2CbsToPsuParts(input){
 const p=new Uint8Array(input),v=new DataView(p.buffer,p.byteOffset,p.byteLength),bad=()=>{throw Error('ps2_save_format');};
 if(p.length<125||String.fromCharCode(...p.subarray(0,4))!=='CFU\0')bad();
 const header=v.getUint32(8,true),length=v.getUint32(12,true),clen=v.getUint32(16,true);
 if(header<124||header>=p.length||header>65536||!length||length>72*1024*1024||
    (clen!==p.length&&clen!==p.length-header))bad();
 if(typeof DecompressionStream!=='function')throw Error('ps2_browser_codec');
 const state=new Uint8Array([95,31,133,111,49,170,59,24,33,185,206,28,7,76,156,180,129,184,239,152,89,174,249,38,227,128,163,41,45,115,81,98,124,100,70,244,52,26,246,225,186,58,13,130,121,10,92,22,113,73,142,172,140,159,53,25,69,148,63,86,12,145,0,11,215,176,221,57,102,161,118,82,19,87,243,187,78,229,220,240,101,132,178,214,223,21,60,99,29,137,20,189,210,54,254,177,202,139,164,198,158,103,71,55,66,109,106,3,146,112,5,125,150,47,64,144,196,241,62,61,1,247,104,30,195,252,114,181,84,207,231,65,228,77,131,85,18,34,9,120,250,222,167,6,8,35,191,15,204,193,151,97,197,74,230,160,17,194,234,116,2,135,213,209,157,183,126,56,96,83,149,141,37,119,16,94,155,127,216,110,218,162,46,32,79,205,143,203,190,90,224,237,44,154,212,226,175,208,169,232,173,122,188,168,242,238,235,245,166,153,40,36,108,43,117,93,248,211,134,23,251,192,123,179,88,219,199,75,255,4,80,233,136,105,201,42,171,253,91,27,138,217,236,39,68,14,51,200,107,147,50,72,182,48,67,165]),encrypted=p.slice(header);let j=0;
 for(let k=0;k<encrypted.length;k++){
  const i=(k+1)&255;j=(j+state[i])&255;const t=state[i];state[i]=state[j];state[j]=t;
  encrypted[k]^=state[(state[i]+state[j])&255];
 }
 // Never let malformed deflate allocate an unbounded output.
 const body=new Uint8Array(length);let written=0;
 const reader=new Blob([encrypted]).stream().pipeThrough(new DecompressionStream('deflate')).getReader();
 try{
  for(;;){const {value,done}=await reader.read();if(done)break;if(value.length>length-written){await reader.cancel();bad();}body.set(value,written);written+=value.length;}
 }catch(e){try{await reader.cancel();}catch{}bad();}finally{reader.releaseLock();}
 if(written!==length)bad();
 const files=[],name=b=>{const i=b.indexOf(0);return b.subarray(0,i<0?b.length:i);};
 for(let at=0;at<length;){
  if(length-at<64||files.length>=4094)bad();
  const h=body.subarray(at,at+64),hv=new DataView(h.buffer,h.byteOffset,h.byteLength),size=hv.getUint32(16,true);
  at+=64;if(size>length-at)bad();
  files.push({name:name(h.subarray(32,64)),mode:hv.getUint16(20,true),created:h.slice(0,8),modified:h.slice(8,16),data:body.subarray(at,at+size)});at+=size;
 }
 const mode=v.getUint32(76,true);
 return {name:name(p.subarray(20,52)),mode:(mode&0x8030)===0x8020?mode:0x8427,created:p.slice(52,60),modified:p.slice(60,68),files};
}
function ps2PartsToPsu(parts){
 const bad=()=>{throw Error('ps2_save_format');},names=new Set();
 const valid=n=>n.length>0&&n.length<=32&&!Array.from(n).some(c=>c<32||c===127||c===47||c===92)&&![ '.', '..' ].includes(String.fromCharCode(...n));
 if(!valid(parts.name)||!parts.files.length||parts.files.length>4094)bad();
 let length=1536;
 for(const f of parts.files){
  const n=String.fromCharCode(...f.name);
  if(!valid(f.name)||names.has(n)||(f.mode&0x8030)!==0x8010)bad();names.add(n);
  length+=512+Math.ceil(f.data.length/1024)*1024;if(length>72*1024*1024)bad();
 }
 const b=new Uint8Array(length),v=new DataView(b.buffer);
 // MAX has no timestamps; use a stable valid date so retries produce identical cards.
 const fallback=new Uint8Array([0,0,0,0,1,1,0xd0,0x07]);
 function entry(at,name,mode,count,created,modified,original){
  if(original)b.set(original.subarray(0,512),at);
  v.setUint16(at,mode,true);v.setUint32(at+4,count,true);
  v.setUint32(at+16,0,true);v.setUint32(at+20,0,true);b.fill(0,at+64,at+96);
  b.set(created||fallback,at+8);b.set(modified||fallback,at+24);b.set(name,at+64);
 }
 entry(0,parts.name,parts.mode,parts.files.length+2,parts.created,parts.modified,parts.entry);
 entry(512,[46],0x8427,0);entry(1024,[46,46],0x8427,0);
 let at=1536;for(const f of parts.files){entry(at,f.name,f.mode,f.data.length,f.created,f.modified,f.entry);at+=512;b.set(f.data,at);at+=Math.ceil(f.data.length/1024)*1024;}
 return b;
}
async function ps2NormalizeSave(input){
 const p=new Uint8Array(input),magic=String.fromCharCode(...p.subarray(0,12));
 if(p.length>72*1024*1024)throw Error('ps2_save_format');
 if(magic==='Ps2PowerSave')return ps2PartsToPsu(ps2MaxToPsuParts(p));
 if(magic.startsWith('CFU\0'))return ps2PartsToPsu(await ps2CbsToPsuParts(p));
 return p;
}

// The caller owns an isolated editor. No card is uploaded unless every selected save succeeds.
// Folder backups produced by the portal are uncompressed, UTF-8 ZIP32.
// Parse the central directory and local headers, preserving every source entry.
function ps2BuildStoredZip(entries){
 const limit=70*1024*1024,encoder=new TextEncoder();
 if(!entries.size||entries.size>4096)throw Error('ps2_card_full');
  let length=22,centralSize=0;
  const all=[...entries].map(([name,item])=>({name:encoder.encode(name),...item}));let content=0;
  for(const item of all){content+=item.data.length;length+=30+item.name.length+item.data.length;centralSize+=46+item.name.length;}
  if(content>limit||length+centralSize>72*1024*1024)throw Error('ps2_card_full');
  const zip=new Uint8Array(length+centralSize),dv=new DataView(zip.buffer),p16=(p,n)=>dv.setUint16(p,n,true),p32=(p,n)=>dv.setUint32(p,n,true);
  let off=0,dirAt=length-22;
  for(const item of all){
   const crc=ps2SaveCrc32(item.data),n=item.name.length,s=item.data.length;
   p32(off,0x04034b50);p16(off+4,20);p16(off+6,0x800);p16(off+12,0x2821);p32(off+14,crc);p32(off+18,s);p32(off+22,s);p16(off+26,n);zip.set(item.name,off+30);zip.set(item.data,off+30+n);
   p32(dirAt,0x02014b50);p16(dirAt+4,20);p16(dirAt+6,20);p16(dirAt+8,0x800);p16(dirAt+14,0x2821);p32(dirAt+16,crc);p32(dirAt+20,s);p32(dirAt+24,s);p16(dirAt+28,n);p32(dirAt+38,item.directory?16:0);p32(dirAt+42,off);zip.set(item.name,dirAt+46);
   off+=30+n+s;dirAt+=46+n;
  }
  p32(dirAt,0x06054b50);p16(dirAt+8,all.length);p16(dirAt+10,all.length);p32(dirAt+12,centralSize);p32(dirAt+16,off);
  return zip;
 }

function ps2FolderEditor(input){
 const bad=()=>{throw Error('ps2_save_format');},bytes=new Uint8Array(input),v=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength);
 const u16=(o)=>v.getUint16(o,true),u32=(o)=>v.getUint32(o,true);
 const limit=70*1024*1024,entries=new Map(),folded=new Set();
 const decoder=new TextDecoder('utf-8',{fatal:true,ignoreBOM:true}),encoder=new TextEncoder();
 const pathSafe=n=>n.length<=512&&!n.startsWith('/')&&!n.includes('\\')&&n.replace(/\/$/,'').split('/').every(p=>p&&p!=='.'&&p!=='..'&&p.length<=200&&!/[\x00-\x1f\x7f:<>\"|?*]/.test(p)&&!/[. ]$/.test(p)&&!/^(CON|PRN|AUX|NUL|COM[0-9]|LPT[0-9])(?:\.|$)/i.test(p));
 const rawName=e=>{const a=e.subarray(64,96),z=a.indexOf(0);return a.slice(0,z<0?a.length:z);};
 const mode=e=>new DataView(e.buffer,e.byteOffset,e.byteLength).getUint16(0,true);
 function add(path,data,directory=false){
  const key=path.replace(/\/$/,'').toLowerCase();
  if(!pathSafe(path)||folded.has(key)||entries.size>=4096)bad();
  folded.add(key);entries.set(path,{data,directory});
 }
 if(bytes.length<22||bytes.length>72*1024*1024)bad();
 const eocd=bytes.length-22;
 if(u32(eocd)!==0x06054b50||u16(eocd+4)||u16(eocd+6)||u16(eocd+20)||u16(eocd+8)!==u16(eocd+10))bad();
 const count=u16(eocd+10),central=u32(eocd+16);if(!count||count>4096||central+u32(eocd+12)!==eocd)bad();
 let at=central,total=0;
 for(let i=0;i<count;i++){
  if(at+46>eocd||u32(at)!==0x02014b50||u16(at+8)!==0x800||u16(at+10)||u16(at+34))bad();
  const crc=u32(at+16),size=u32(at+24),nl=u16(at+28),extra=u16(at+30),comment=u16(at+32),offset=u32(at+42);
  if(size!==u32(at+20)||at+46+nl+extra+comment>eocd||offset+30>central||u32(offset)!==0x04034b50||u16(offset+6)!==0x800||u16(offset+8)||u32(offset+14)!==crc||u32(offset+18)!==size||u32(offset+22)!==size||u16(offset+26)!==nl)bad();
  const name=decoder.decode(bytes.subarray(at+46,at+46+nl)),local=decoder.decode(bytes.subarray(offset+30,offset+30+nl));
  const dataAt=offset+30+nl+u16(offset+28),directory=name.endsWith('/');
  if(name!==local||dataAt+size>central||(directory&&size)||size>limit-total)bad();
  const data=bytes.slice(dataAt,dataAt+size);if(ps2SaveCrc32(data)!==crc)bad();
  add(name,data,directory);total+=size;at+=46+nl+extra+comment;
 }
 if(at!==eocd||!entries.has('_pcsx2_superblock'))bad();
 const marker=entries.get('_pcsx2_superblock').data;
 if(marker.length!==0&&(marker.length!==8192||String.fromCharCode(...marker.subarray(0,28))!=='Sony PS2 Memory Card Format '))bad();
 // Refuse file/directory aliases even when the ZIP omitted explicit parent entries.
 for(const path of entries.keys()){const parts=path.replace(/\/$/,'').split('/');for(let i=1;i<parts.length;i++){const parent=parts.slice(0,i).join('/');if(entries.has(parent)||folded.has(parent.toLowerCase())&&!entries.has(parent+'/'))bad();}}
 const reserved=n=>n.toLowerCase().startsWith('_pcsx2_');
 const roots=()=>[...new Set([...entries.keys()].filter(p=>p.includes('/')).map(p=>p.split('/')[0]).filter(n=>!reserved(n)))].sort();
 // PCSX2 uses UTF-8 host paths. Keep the original byte sequence in the
 // native metadata, and never pretend Shift-JIS filename bytes are UTF-8.
 const validHostName=n=>pathSafe(n)&&!reserved(n)&&!n.includes('/')&&!n.includes('%')&&!n.toLowerCase().endsWith('.part');
 const toBytes=n=>{const b=encoder.encode(n);if(!b.length||b.length>31||!validHostName(n))bad();return b;};
 const fromBytes=b=>{let n;try{n=decoder.decode(b);}catch{throw Error('ps2_filename_encoding');}
  const roundtrip=toBytes(n);if(roundtrip.length!==b.length||roundtrip.some((x,i)=>x!==b[i]))throw Error('ps2_filename_encoding');return n;};
 function meta(path,n,directory){
  const raw=entries.get(path)?.data;
  if(raw&&raw.length>=96){const e=new Uint8Array(512);e.set(raw.subarray(0,512));if((mode(e)&0x8030)!==(directory?0x8020:0x8010))bad();return e;}
  const e=new Uint8Array(512),dv=new DataView(e.buffer);dv.setUint16(0,directory?0x8427:0x8497,true);e.set(toBytes(n),64);
  const date=[0,0,0,0,1,1,0xd0,7];e.set(date,8);e.set(date,24);return e;
 }
 function parts(n){
  if(!roots().includes(n))bad();
  const d=meta(n+'/_pcsx2_meta_directory',n,true),files=[];
  for(const [path,item] of entries){
   if(!path.startsWith(n+'/')||item.directory)continue;
   const relative=path.slice(n.length+1);
   if(reserved(relative.split('/')[0]))continue;
   if(relative.includes('/'))bad(); // PSU cannot represent nested subdirectories.
   const e=meta(n+'/_pcsx2_meta/'+relative,relative,false);
   files.push({name:rawName(e),mode:mode(e),created:e.slice(8,16),modified:e.slice(24,32),entry:e,data:item.data});
  }
  return {name:rawName(d),mode:mode(d),created:d.slice(8,16),modified:d.slice(24,32),entry:d,files};
 }
 function details(previews=false){
  let previewBudget=24,animationBudget=4*1024*1024;
  return roots().map(id=>{
   let title=id,size=0,files=0,displayIcon='';
   for(const [path,item] of entries){
    if(!path.startsWith(id+'/')||item.directory||path.slice(id.length+1).split('/').some(reserved))continue;
    size+=item.data.length;files++;
    if(path.toLowerCase()===(id+'/icon.sys').toLowerCase()&&item.data.length>=260&&String.fromCharCode(...item.data.subarray(0,4))==='PS2D'){
     displayIcon=ps2IconFilename(item.data);
     const raw=item.data.subarray(192,260),z=raw.indexOf(0);
     try{title=new TextDecoder('shift_jis',{fatal:true}).decode(raw.subarray(0,z<0?raw.length:z)).replace(/[\u0000-\u001f\u007f\u202a-\u202e\u2066-\u2069]/g,' ').trim()||id;}catch{}
    }
   }
   const record={id,title,bytes:size,files,modified:''};
   const model=displayIcon?entries.get(id+'/'+displayIcon):null;
   if(previews&&previewBudget>0&&model&&!model.directory){--previewBudget;try{record.preview=ps2RenderSaveIcon(model.data);if(record.preview&&model.data.length<=animationBudget&&ps2IconLoopSeconds(model.data)>0){animationBudget-=model.data.length;record.animationModel=model.data;}}catch{}}
   return record;
  }).sort((a,b)=>a.title.localeCompare(b.title)||a.id.localeCompare(b.id));
 }
 function readTree(id){
  if(!roots().includes(id))bad();
  function walk(path,depth){
   if(depth>10)bad();
   const e=meta(path+'/_pcsx2_meta_directory',path.split('/').pop(),true),children=[],names=new Set();
   for(const key of entries.keys()){
    if(!key.startsWith(path+'/'))continue;
    const relative=key.slice(path.length+1);if(!relative)continue;
    const name=relative.split('/')[0];if(reserved(name))continue;names.add(name);
   }
   for(const name of names){
    const child=path+'/'+name,item=entries.get(child);
    if(item&&!item.directory){
     const e=meta(path+'/_pcsx2_meta/'+name,name,false);
     if(fromBytes(rawName(e))!==name)bad();
     children.push({e,data:item.data.slice()});
    }else children.push(walk(child,depth+1));
   }
   if(fromBytes(rawName(e))!==path.split('/').pop())bad();
   return {e,children};
  }
  return walk(id,0);
 }
 function importTree(tree){
  const id=fromBytes(rawName(tree.e));
  if([...entries.keys()].some(p=>p.split('/')[0].toLowerCase()===id.toLowerCase()))throw Error('ps2_save_exists');
  const planned=new Map(),names=new Set();
  function plan(path,data,directory=false){
   const key=path.replace(/\/$/,'').toLowerCase();
   if(!pathSafe(path)||folded.has(key)||names.has(key))bad();
   names.add(key);planned.set(path,{data:data.slice(),directory});
  }
  function walk(node,path,depth){
   if(depth>10)bad();
   if((mode(node.e)&0x8030)===0x8020&&Array.isArray(node.children)){
    plan(path+'/',new Uint8Array(0),true);plan(path+'/_pcsx2_meta_directory',node.e);
    for(const child of node.children)walk(child,path+'/'+fromBytes(rawName(child.e)),depth+1);
   }else if((mode(node.e)&0x8030)===0x8010&&node.data instanceof Uint8Array){
    const split=path.lastIndexOf('/');if(split<0)bad();
    plan(path,node.data);plan(path.slice(0,split)+'/_pcsx2_meta/'+path.slice(split+1),node.e);
   }else bad();
  }
  walk(tree,id,0);
  if(entries.size+planned.size>4096||[...entries.values(),...planned.values()].reduce((sum,e)=>sum+e.data.length,0)+8192>limit)throw Error('ps2_card_full');
  if(!entries.get('_pcsx2_superblock').data.length){const blank=ps2PrepareBlankCard(new Uint8Array(8192*1024).fill(255));entries.get('_pcsx2_superblock').data=blank.slice(0,8192);}
  for(const [path,item] of planned)add(path,item.data,item.directory);
  return {bytes:snapshot(),name:id};
 }
 function snapshot(){return ps2BuildStoredZip(entries);}
 function importPsu(input){
  const {d,files}=ps2ParseSaveEntries(input),n=fromBytes(rawName(d));
  if([...entries.keys()].some(p=>p.replace(/\/$/,'').split('/')[0].toLowerCase()===n.toLowerCase()))throw Error('ps2_save_exists');
  const names=new Set(),planned=[[n+'/_pcsx2_meta_directory',d]];
  for(const f of files){
   const name=fromBytes(rawName(f.e));
   if(names.has(name.toLowerCase()))bad();names.add(name.toLowerCase());
   planned.push([n+'/'+name,f.data],[n+'/_pcsx2_meta/'+name,f.e]);
  }
  // Reject path and size problems before mutating the isolated editor.
  if(entries.size+planned.length>4096)throw Error('ps2_card_full');
  if([...entries.values()].reduce((sum,e)=>sum+e.data.length,0)+planned.reduce((sum,e)=>sum+e[1].length,0)+8192>limit)throw Error('ps2_card_full');
  // Newly created folder cards need a formatted superblock before the engine indexes files.
  if(!entries.get('_pcsx2_superblock').data.length){const blank=ps2PrepareBlankCard(new Uint8Array(8192*1024).fill(255));entries.get('_pcsx2_superblock').data=blank.slice(0,8192);}
  for(const [path,data] of planned)add(path,data.slice());
  return {bytes:snapshot(),name:n};
 }
 function exportSave(n){
  if(!roots().includes(n))bad();
  const nested=[...entries.keys()].some(path=>path.startsWith(n+'/')&&!reserved(path.slice(n.length+1).split('/')[0])&&path.slice(n.length+1).replace(/\/$/,'').includes('/'))||
   [...entries].some(([path,item])=>item.directory&&path.startsWith(n+'/')&&path!==n+'/'&&!reserved(path.slice(n.length+1).split('/')[0]));
  if(!nested)return {bytes:ps2PartsToPsu(parts(n)),extension:'.psu'};
  // A single-save folder-card backup keeps nested directories and native metadata.
  const chosen=new Map([['_pcsx2_superblock',entries.get('_pcsx2_superblock')]]);
  for(const [path,item] of entries)if(path.startsWith(n+'/'))chosen.set(path,item);
  return {bytes:ps2BuildStoredZip(chosen),extension:'.ps2.zip'};
 }
 function deleteSave(n){
  if(!roots().includes(n))bad();
  // Match an exact root (not a prefix of another save) and include native
  // metadata for its descendants. The superblock and other roots stay intact.
  for(const path of [...entries.keys()])if(path.startsWith(n+'/')){
   entries.delete(path);folded.delete(path.replace(/\/$/,'').toLowerCase());
  }
  return {bytes:snapshot(),name:n};
 }
 return {list:roots,details,space:()=>null,exportPsu:n=>ps2PartsToPsu(parts(n)),exportSave,importPsu,importTree,readTree,deleteSave};
}

async function ps2ImportBatch(editor,files,onProgress=()=>{},folder=false){
 if(!files.length||files.length>16||files.some(f=>!Number.isSafeInteger(f.size)||f.size<=0)||files.reduce((n,f)=>n+f.size,0)>72*1024*1024)throw Error('ps2_save_format');
 const preserved=editor.list().map(name=>({name,bytes:editor.exportSave(name).bytes}));
 const names=[];let result;
 for(let i=0;i<files.length;i++){
  onProgress(i,files.length);
  const input=new Uint8Array(await files[i].arrayBuffer());
  if(input.length!==files[i].size)throw Error('ps2_save_format');
  if(input.length>=4&&input[0]===80&&input[1]===75&&input[2]===3&&input[3]===4){
   const source=ps2FolderEditor(input),ids=source.list();
   if(!ids.length||names.length+ids.length>16)throw Error('ps2_save_format');
   for(const id of ids){result=editor.importTree(source.readTree(id));names.push(result.name);}
  }else{result=editor.importPsu(await ps2NormalizeSave(input));names.push(result.name);}
 }
 const reopened=folder?ps2FolderEditor(result.bytes):ps2CardEditor(result.bytes);
 for(const old of preserved){if(!reopened.list().includes(old.name))throw Error('ps2_card_fat');const bytes=reopened.exportSave(old.name).bytes;if(bytes.length!==old.bytes.length||bytes.some((value,i)=>value!==old.bytes[i]))throw Error('ps2_card_fat');}
 for(const name of names){
  if(!reopened.list().includes(name))throw Error('ps2_card_fat');
  reopened.exportSave(name);
 }
 return {bytes:result.bytes,names};
}
// Compare decoded save trees for folder cards: ZIP order is not identity.
function ps2VerifyPublishedCard(expected,actual,folder=false){
 const a=expected.list().slice().sort(),b=actual.list().slice().sort();
 const equal=(x,y)=>x.length===y.length&&!x.some((v,i)=>v!==y[i]);
 const key=n=>Array.from(n.e.subarray(64,96),v=>v.toString(16).padStart(2,'0')).join('');
 const treeEqual=(x,y)=>{
  if(!equal(x.e,y.e)||!!x.children!==!!y.children)return false;
  if(!x.children)return !!x.data&&!!y.data&&equal(x.data,y.data);
  const sorted=nodes=>nodes.slice().sort((u,v)=>key(u)<key(v)?-1:key(u)>key(v)?1:0);
  const xc=sorted(x.children),yc=sorted(y.children);
  return xc.length===yc.length&&xc.every((node,i)=>treeEqual(node,yc[i]));
 };
 if(!equal(a,b))return false;
 return a.every(name=>folder?treeEqual(expected.readTree(name),actual.readTree(name)):
  equal(expected.exportSave(name).bytes,actual.exportSave(name).bytes));
}
function ps2DeleteOne(editor,name,folder=false){
 const before=editor.list().slice().sort();
 if(!before.includes(name))throw Error('ps2_save_format');
 const result=editor.deleteSave(name),reopened=folder?ps2FolderEditor(result.bytes):ps2CardEditor(result.bytes);
 const expected=before.filter(n=>n!==name),actual=reopened.list().slice().sort();
 if(expected.length!==actual.length||expected.some((n,i)=>n!==actual[i]))throw Error('ps2_card_fat');
 return result;
}
// Verify the actual selected card after the server commits a deletion.
async function ps2DeleteVerified(card,name,revision,readCard,requestDelete){
 const current=await readCard(card);
 if(current.revision!==revision)throw Error('ps2_card_changed');
 const removed=ps2DeleteOne(current,name,card.folder);
 const expected=card.folder?ps2FolderEditor(removed.bytes):ps2CardEditor(removed.bytes);
 const result=await requestDelete();
 try{
  const actual=await readCard(card);
  if(!ps2VerifyPublishedCard(expected,actual,card.folder))throw Error('ps2_card_fat');
 }catch(error){throw Error('ps2_delete_verify_failed');}
 return result;
}
let ps2ExportBusy=false;
const ps2EditError=error=>{
 const labels={
  ps2_card_format:pt?'Formato de cartão PS2 incompatível ou inválido.':es?'Tarjeta sin formato o incompatible.':'Unsupported PS2 card or invalid filesystem.',
  ps2_card_badblocks:pt?'Cartão com blocos defeituosos; edição recusada.':es?'Tarjeta con bloques dañados.':'Card has bad blocks; editing refused.',
  ps2_card_fat:pt?'Estrutura do cartão inválida.':es?'Estructura de tarjeta inválida.':'Invalid card filesystem.',
  ps2_card_ecc:pt?'Erro de integridade ECC no cartão.':es?'Error de integridad ECC.':'Card ECC integrity error.',
  ps2_card_journal:pt?'O cartão precisa de recuperação. A importação foi bloqueada para preservar os dados.':es?'La tarjeta necesita recuperación. Se bloqueó la importación para proteger los datos.':'The card needs recovery. Import was blocked to protect your data.',
  ps2_delete_verify_failed:pt?'A exclusão foi enviada, mas a conferência do cartão falhou. Verifique o backup antes de usar o cartão.':es?'Se envió la eliminación, pero falló la verificación de la tarjeta. Comprueba la copia antes de usarla.':'Deletion was sent but card verification failed. Check the backup before using the card.',
  ps2_verify_failed:pt?'O cartão foi enviado, mas a conferência final falhou. Não use o cartão até verificar o backup.':es?'Se envió la tarjeta, pero falló la verificación final. No la uses hasta comprobar la copia.':'The card was sent but final verification failed. Check the backup before using the card.',
  ps2_save_preservation:pt?'A importação alteraria saves existentes. Nada foi substituído.':es?'La importación alteraría partidas existentes. No se reemplazó nada.':'The import would change existing saves. Nothing was replaced.',
  ps2_card_in_use:pt?'Cartão reservado, associado a um perfil ou com sessões PS2 salvas. A remoção foi bloqueada.':es?'Tarjeta reservada, vinculada a un perfil o con sesiones PS2 guardadas.':'Reserved card, profile association, or saved PS2 sessions. Removal blocked.',
  ps2_card_changed:pt?'O cartão mudou. Feche e abra novamente a lista de saves.':es?'La tarjeta cambió. Vuelve a abrir la lista de partidas.':'The card changed. Reopen the save list.',
  ps2_save_format:pt?'Save inválido ou incompatível.':es?'Partida PSU inválida o incompatible.':'Invalid or unsupported save.',
  ps2_save_exists:pt?'Esse save já existe no cartão; nada foi substituído.':es?'La partida ya existe; no se ha reemplazado.':'Save already exists; nothing was replaced.',
  ps2_browser_codec:pt?'Atualize o navegador para importar saves CodeBreaker.':es?'Actualiza el navegador para importar CodeBreaker.':'Update your browser to import CodeBreaker saves.',
  ps2_filename_encoding:pt?'Nome de arquivo incompatível com cartão em pasta. Importe em um cartão convencional.':es?'Nombre incompatible con tarjeta en carpeta. Usa una tarjeta en archivo.':'Filename incompatible with folder cards. Use a file-based card.',
  ps2_card_full:pt?'Espaço insuficiente no cartão.':es?'Espacio insuficiente.':'Not enough card space.'
 };return labels[error.message]||libraryReason(error);
};
async function ps2ReadCard(card){
 const response=await api('/api/v1/ps2/cards/file?name='+encodeURIComponent(card.name));
 const data=await response.arrayBuffer();
 if(card.folder){if(data.byteLength>72*1024*1024)throw Error('disk');const editor=ps2FolderEditor(data);editor.revision=sha256(new Uint8Array(data));return editor;}
 if(data.byteLength!==card.bytes)throw Error('disk');
 const editor=ps2CardEditor(data);editor.revision=sha256(new Uint8Array(data));return editor;
}
function ps2EditTarget(card,revision){
 if(!card.name||!/^[0-9a-f]{64}$/.test(revision))throw Error('ps2_card_changed');
 return {filename:card.name+(card.folder?'.zip':''),target:{key:'content',base:'/api/v1/content/uploads',tag:'ps2edit:'+revision,metadata:{kind:'ps2edit',application:revision,destination:'internal'},rate:'ps2-import-rate',eta:'ps2-import-eta'}};
}
function ps2SaveDownload(data,filename){
 const url=URL.createObjectURL(new Blob([data],{type:'application/octet-stream'})),link=document.createElement('a');
 link.href=url;link.download=filename;document.body.appendChild(link);link.click();link.remove();
 setTimeout(()=>URL.revokeObjectURL(url),60000);
}
const ps2WizardWords=pt?{import:'Importar saves',export:'Exportar saves',manage:'Gerenciar memory cards',card:'1. Escolha o memory card',pick:'2. Escolha os arquivos de save',review:'3. Revise e confirme',select:'Selecionar cartão',chooseSave:'2. Escolha o save ou exporte o cartão inteiro',prepare:'Revisar importação',confirm:'Confirmar importação',cancel:'Voltar',ready:'Saves a adicionar',backup:'O cartão selecionado receberá os saves. Um backup será criado antes de gravar.'}:es?{import:'Importar partidas',export:'Exportar partidas',manage:'Gestionar tarjetas',card:'1. Elige la tarjeta',pick:'2. Elige los archivos',review:'3. Revisa y confirma',select:'Elegir tarjeta',chooseSave:'2. Elige la partida o exporta toda la tarjeta',prepare:'Revisar importación',confirm:'Confirmar importación',cancel:'Volver',ready:'Partidas a añadir',backup:'Las partidas se añadirán a la tarjeta seleccionada. Se creará una copia antes de guardar.'}:{import:'Import saves',export:'Export saves',manage:'Manage memory cards',card:'1. Choose the memory card',pick:'2. Choose save files',review:'3. Review and confirm',select:'Select card',chooseSave:'2. Choose a save or export the entire card',prepare:'Review import',confirm:'Confirm import',cancel:'Back',ready:'Saves to add',backup:'Saves will be added to the selected card. A backup will be created before writing.'};
let ps2CardMode='manage',ps2StopPreview=null;
async function openPs2Cards(mode,toggle=false){
 if(ps2ExportBusy||contentRunning||running||systemRunning||!state.ps2_card_export)return;
 const panel=$('ps2-card-export'),list=$('ps2-card-items'),note=$('ps2-card-note'),step=$('ps2-wizard-step');
 if(toggle&&!panel.hidden&&mode===ps2CardMode){panel.hidden=true;list.replaceChildren();return;}
 if(ps2StopPreview)ps2StopPreview();
 ps2CardMode=mode;panel.hidden=false;list.replaceChildren();note.textContent='';step.textContent=mode==='manage'?'':ps2WizardWords.card;
 ps2ExportBusy=true;
 try{
  let data=await(await api('/api/v1/ps2/cards')).json();
  // A console that never opened a PS2 game has no card yet: importing makes the one the games use first.
  if(mode==='import'&&!data.cards.some(card=>card.folder||card.bytes!==131072)&&!(state.content?.id&&state.content.phase!=='complete')){
   note.textContent=pt?'Criando o primeiro memory card…':es?'Creando la primera tarjeta de memoria…':'Creating the first memory card…';
   const blank=ps2PrepareBlankCard(new Uint8Array(8192*1056).fill(255)),target=ps2Target('ps2card');
   contentRunning=true;stopped=false;rates=[];render();
   try{await sendFile(new File([blank],'Mcd001.ps2',{lastModified:0,type:'application/octet-stream'}),'Mcd001.ps2',target);}
   finally{contentRunning=false;currentXHR=null;for(const id of [target.rate,target.eta])$(id).textContent='';}
   data=await(await api('/api/v1/ps2/cards')).json();
   note.textContent=pt?'Este console ainda não tinha memory card: criei o primeiro. Agora escolha os saves.':es?'Esta consola aún no tenía tarjeta de memoria: se creó la primera. Ahora elige las partidas.':'This console had no memory card yet, so the first one was created. Now choose the saves.';
  }
  if(!data.cards.length){note.textContent=pt?'Nenhum memory card disponível.':es?'No hay tarjetas disponibles.':'No memory cards available.';return;}
  for(const card of data.cards){
   const item=document.createElement('li'),label=document.createElement('span'),button=document.createElement('button');
   const title=document.createElement('b'),meta=document.createElement('small'),actions=document.createElement('div');
   title.textContent=card.name;meta.textContent=card.folder?(pt?'Cartão em pasta':es?'Tarjeta en carpeta':'Folder card'):size(card.bytes);label.append(title,meta);
   actions.className='row-actions';
   button.textContent=card.folder?(pt?'Exportar ZIP':es?'Exportar ZIP':'Export ZIP'):(pt?'Exportar cartão':es?'Exportar tarjeta':'Export card');
   button.addEventListener('click',async()=>{
    if(ps2ExportBusy)return;
    ps2ExportBusy=true;button.disabled=true;note.textContent='';
    try{
     const response=await api('/api/v1/ps2/cards/file?name='+encodeURIComponent(card.name));
     const blob=await response.blob();
     if(card.folder?(!blob.size||blob.size>72*1024*1024||!blob.type.includes('zip')):blob.size!==card.bytes)throw Error('disk');
     const url=URL.createObjectURL(blob),link=document.createElement('a');
     link.href=url;link.download=card.folder?card.name+'.zip':card.name;document.body.appendChild(link);link.click();link.remove();
     setTimeout(()=>URL.revokeObjectURL(url),60000);
     note.textContent=pt?'Memory card exportado.':es?'Tarjeta exportada.':'Memory card exported.';
    }catch(error){note.textContent=libraryReason(error);}
    finally{ps2ExportBusy=false;button.disabled=false;}
   });
   const manage=document.createElement('button'),panel=document.createElement('div');
   manage.textContent=mode==='manage'?(pt?'Gerenciar saves':es?'Gestionar partidas':'Manage saves'):ps2WizardWords.select;manage.setAttribute('aria-expanded','false');panel.className='ps2-save-detail';panel.hidden=true;
   manage.addEventListener('click',async()=>{
    if(ps2ExportBusy||contentRunning)return;
    if(ps2StopPreview)ps2StopPreview();
    if(!panel.hidden){panel.hidden=true;panel.replaceChildren();manage.setAttribute('aria-expanded','false');return;}
    // Keep only one expanded card, just like the rest of the portal's detail views.
    for(const detail of list.querySelectorAll('.ps2-save-detail')){detail.hidden=true;detail.replaceChildren();}
    for(const control of list.querySelectorAll('[aria-expanded]'))control.setAttribute('aria-expanded','false');
    ps2ExportBusy=true;manage.disabled=true;note.textContent='';
    try{
     const editor=await ps2ReadCard(card);panel.replaceChildren();panel.hidden=false;manage.setAttribute('aria-expanded','true');
     const records=editor.details(true),heading=document.createElement('h3'),saves=document.createElement('ul'),capacity=document.createElement('p'),meter=document.createElement('progress');
     heading.textContent=(mode==='import'?ps2WizardWords.pick:mode==='export'?ps2WizardWords.chooseSave:(pt?'Saves':es?'Partidas':'Saves'))+' · '+card.name+' ('+records.length+')';
     const space=editor.space();panel.append(heading);
     if(space){capacity.textContent=size(space.free)+(pt?' livres de ':es?' libres de ':' free of ')+size(space.total);meter.max=space.total;meter.value=space.total-space.free;meter.setAttribute('aria-label',capacity.textContent);meter.className='ps2-card-capacity';panel.append(capacity,meter);}
     saves.className='items ps2-save-grid';panel.append(saves);
     if(!records.length){const empty=document.createElement('li');empty.className='empty';empty.textContent=pt?'Nenhum save.':es?'Sin partidas.':'No saves.';saves.append(empty);}
     let armedDelete=null;
     const deleteButtons=new Map();
     const deleteLabel=pt?'Excluir':es?'Eliminar':'Delete';
     const resetDelete=()=>{armedDelete=null;for(const b of deleteButtons.values())b.textContent=deleteLabel;};
     for(const record of records){
      const name=record.id,row=document.createElement('li'),title=document.createElement('span'),exportSave=document.createElement('button');
      const saveName=document.createElement('b'),saveMeta=document.createElement('small');
      const icon=document.createElement('span');icon.className='ps2-save-preview';icon.textContent='PS2';icon.setAttribute('aria-hidden','true');
      if(record.preview){
       const canvas=document.createElement('canvas');canvas.width=96;canvas.height=96;
       const ctx=canvas.getContext?.('2d');
        if(ctx){
         const image=ctx.createImageData(96,96),draw=pixels=>{image.data.set(pixels);ctx.putImageData(image,0,0);};
         draw(record.preview);icon.textContent='';icon.append(canvas);
         if(record.animationModel){
          const play=document.createElement('button'),playText=pt?'Animar ícone':es?'Animar icono':'Animate icon';
          play.type='button';play.className='ps2-icon-play';play.textContent=playText;
          function stop(){if(ps2StopPreview===stop)ps2StopPreview=null;draw(record.preview);play.textContent=playText;}
          play.addEventListener('click',()=>{
           if(ps2ExportBusy)return;
           if(ps2StopPreview){const previous=ps2StopPreview;previous();if(previous===stop)return;}
           const seconds=ps2IconLoopSeconds(record.animationModel);if(!seconds)return;
           const frames=Math.max(4,Math.min(48,Math.ceil(seconds*12))),delay=seconds*1000/frames;
           let frame=0;play.textContent=pt?'Parar':es?'Parar':'Stop';ps2StopPreview=stop;
           const tick=()=>{
            if(ps2StopPreview!==stop)return;
            if(!canvas.isConnected||panel.hidden||$('ps2-card-export').hidden||$('ps2-import').hidden||document.hidden||frame>=frames){stop();return;}
            const pixels=ps2RenderSaveIcon(record.animationModel,frame/frames);
            if(!pixels){stop();return;}
            draw(pixels);frame++;setTimeout(tick,delay);
           };
           tick();
          });
          title.append(play);
         }
        }
      }
      title.className='ps2-save-label';title.append(icon);
      saveName.textContent=record.title;saveMeta.textContent=[record.title===name?'':name,size(record.bytes),record.modified?new Intl.DateTimeFormat(pt?'pt-BR':es?'es':'en',{timeZone:'UTC',dateStyle:'medium'}).format(new Date(record.modified+'T00:00:00Z')):''].filter(Boolean).join(' · ');title.append(saveName,saveMeta);exportSave.textContent=pt?'Exportar':es?'Exportar':'Export';
      exportSave.addEventListener('click',async()=>{
       if(ps2ExportBusy||contentRunning)return;
       ps2ExportBusy=true;exportSave.disabled=true;
       try{const current=await ps2ReadCard(card),result=current.exportSave(name);ps2SaveDownload(result.bytes,name.replace(/[^a-zA-Z0-9._-]/g,'_')+result.extension);}
       catch(error){note.textContent=ps2EditError(error);}
       finally{ps2ExportBusy=false;exportSave.disabled=false;}
      });
      const remove=document.createElement('button'),cancel=document.createElement('button'),saveActions=document.createElement('div');
      saveActions.className='row-actions';remove.className='danger';remove.textContent=deleteLabel;
      cancel.textContent=pt?'Cancelar':es?'Cancelar':'Cancel';cancel.hidden=true;deleteButtons.set(name,remove);
      cancel.addEventListener('click',()=>{resetDelete();cancel.hidden=true;note.textContent='';});
      remove.addEventListener('click',async()=>{
       if(ps2ExportBusy||running||contentRunning||systemRunning||state.system?.busy||state.transfer?.busy)return;
       if(armedDelete!==name){
        resetDelete();for(const c of saves.querySelectorAll('.ps2-delete-cancel'))c.hidden=true;
        armedDelete=name;remove.textContent=pt?'Confirmar exclusão':es?'Confirmar eliminación':'Confirm deletion';
        cancel.hidden=false;note.textContent=(pt?'Excluir deste cartão: ':es?'Eliminar de esta tarjeta: ':'Delete from this card: ')+record.title+(pt?'. Um backup será criado automaticamente.':es?'. Se creará una copia de seguridad.':'. A backup will be created automatically.');return;
       }
       resetDelete();cancel.hidden=true;const pending=state.content||{};
       if(pending.id&&pending.phase!=='complete'&&!pending.tag?.startsWith('ps2edit:')){note.textContent=libraryReason(Error('busy'));return;}
       ps2ExportBusy=true;contentRunning=true;stopped=false;rates=[];remove.disabled=true;render();
       try{
        const raw=card.folder?new TextEncoder().encode(name):Uint8Array.from(name,c=>c.charCodeAt(0));
        const hex=Array.from(raw,c=>c.toString(16).padStart(2,'0')).join('');
        const result=await ps2DeleteVerified(card,name,editor.revision,ps2ReadCard,
         async()=>await(await api('/api/v1/ps2/cards/delete-save?name='+encodeURIComponent(card.name)+'&save='+hex+'&revision='+editor.revision,{method:'POST'})).json());
        panel.hidden=true;manage.setAttribute('aria-expanded','false');
        note.textContent=(pt?'Save excluído. Backup: ':es?'Partida eliminada. Copia: ':'Save deleted. Backup: ')+result.backup;
       }catch(error){note.textContent=ps2EditError(error);}
       finally{ps2ExportBusy=false;contentRunning=false;currentXHR=null;remove.disabled=false;try{await refresh();}catch{}render();}
      });
      cancel.className='ps2-delete-cancel';if(mode==='manage')saveActions.append(exportSave,remove,cancel);else if(mode==='export')saveActions.append(exportSave);row.append(title,saveActions);saves.append(row);
     }
     const input=document.createElement('input'),add=document.createElement('button'),hint=document.createElement('p'),drop=document.createElement('label'),pick=document.createElement('strong'),formats=document.createElement('span'),pickedName=document.createElement('span'),buttons=document.createElement('div');
     input.type='file';input.multiple=true;input.accept='.psu,.sps,.xps,.max,.cbs,.zip';add.textContent=ps2WizardWords.prepare;add.className='primary';add.disabled=true;
     let prepared=null;const review=document.createElement('p'),back=document.createElement('button');review.className='ps2-save-review';review.setAttribute('aria-live','polite');review.hidden=true;back.textContent=ps2WizardWords.cancel;back.hidden=true;
     const resetReview=()=>{prepared=null;review.hidden=true;back.hidden=true;input.disabled=false;add.textContent=ps2WizardWords.prepare;add.disabled=!input.files.length;};
     back.addEventListener('click',()=>{if(!ps2ExportBusy)resetReview();});
     drop.className='drop';pick.textContent=pt?'Selecionar saves':es?'Seleccionar partidas':'Choose saves';formats.textContent='PSU, MAX, CBS, SPS, XPS';pickedName.className='picked';buttons.className='actions';
     input.addEventListener('change',()=>{resetReview();const selected=Array.from(input.files);pickedName.textContent=selected.length===1?selected[0].name:selected.length?selected.length+(pt?' arquivos selecionados':es?' archivos seleccionados':' files selected'):'';add.disabled=!selected.length;});
     drop.append(input,pick,formats,pickedName);buttons.append(back,add);
     hint.textContent=pt?'Os saves serão adicionados a '+card.name+'. Um backup separado será criado.':es?'Las partidas se añadirán a '+card.name+'. Se creará una copia.':'Saves will be added to '+card.name+'. A separate backup will be created.';
     add.addEventListener('click',async()=>{
      const selected=Array.from(input.files),pending=state.content||{};
      if(!selected.length||ps2ExportBusy||running||contentRunning||systemRunning||state.system?.busy||state.transfer?.busy)return;
      if(pending.id&&pending.phase!=='complete'&&!pending.tag?.startsWith('ps2edit:')){note.textContent=libraryReason(Error('busy'));return;}
      if(selected.length>16||selected.reduce((n,f)=>n+f.size,0)>72*1024*1024){note.textContent=pt?'Selecione até 16 saves, com no máximo 72 MiB no total.':es?'Selecciona hasta 16 partidas, con un máximo de 72 MiB en total.':'Select up to 16 saves, no more than 72 MiB in total.';return;}
      ps2ExportBusy=true;contentRunning=true;stopped=false;rates=[];add.disabled=true;note.textContent='';render();
      try{
       if(!prepared){
        const current=await ps2ReadCard(card);
        const result=await ps2ImportBatch(current,selected,(index,total)=>{
         if(stopped)throw Error('paused');
         note.textContent=(pt?'Preparando saves':es?'Preparando partidas':'Preparing saves')+' '+(index+1)+'/'+total;
        },card.folder);
        if(stopped)throw Error('paused');
        prepared={result,revision:current.revision};
        review.textContent=ps2WizardWords.review+' · '+card.name+'\n'+ps2WizardWords.ready+': '+result.names.join(', ')+'\n'+ps2WizardWords.backup;
        review.hidden=false;back.hidden=false;input.disabled=true;add.textContent=ps2WizardWords.confirm;note.textContent='';return;
       }
       const {result,revision}=prepared;
       // Check the selected card again before sending the full image. The
       // server still enforces this revision under its publication lock.
       const latest=await ps2ReadCard(card);
       if(latest.revision!==revision)throw Error('ps2_card_changed');
       const {filename,target}=ps2EditTarget(card,revision);
       const output=new File([result.bytes],filename,{lastModified:0,type:'application/octet-stream'});
       if(pending.id&&pending.phase!=='complete'&&(pending.name!==filename||pending.tag!==target.tag))throw Error('busy');
       $('ps2-import-kind').value='ps2card';
       note.textContent=pt?'Atualizando cartão…':es?'Actualizando tarjeta…':'Updating card…';
       await sendFile(output,filename,target);
       if(!stopped){
        const updated=await ps2ReadCard(card);
        const expected=card.folder?ps2FolderEditor(result.bytes):ps2CardEditor(result.bytes);
        if(!ps2VerifyPublishedCard(expected,updated,card.folder))throw Error('ps2_verify_failed');
        panel.hidden=true;manage.setAttribute('aria-expanded','false');
        note.textContent=(pt?'Saves adicionados a ':es?'Partidas añadidas a ':'Saves added to ')+card.name;
        input.value='';pickedName.textContent='';resetReview();
       }
      }catch(error){resetReview();note.textContent=ps2EditError(error);}
      finally{ps2ExportBusy=false;contentRunning=false;currentXHR=null;add.disabled=!input.files.length;try{await refresh();}catch{}render();}
     });
     if(mode!=='export')panel.append(drop,review,buttons,hint);
    }catch(error){panel.hidden=true;manage.setAttribute('aria-expanded','false');note.textContent=ps2EditError(error);}
    finally{ps2ExportBusy=false;manage.disabled=false;}
   });
   if(mode!=='import')actions.append(button);
   if(card.folder||card.bytes!==131072)actions.append(manage);
   else if(mode==='import')continue;
   if(mode==='manage'){
    const archive=document.createElement('button'),cancelArchive=document.createElement('button');
    const removeText=pt?'Remover cartão':es?'Retirar tarjeta':'Remove card';
    archive.className='danger';archive.textContent=removeText;
    cancelArchive.textContent=pt?'Cancelar':es?'Cancelar':'Cancel';cancelArchive.hidden=true;
    let revision='';
    const reset=()=>{revision='';archive.textContent=removeText;cancelArchive.hidden=true;};
    cancelArchive.addEventListener('click',()=>{if(!ps2ExportBusy){reset();note.textContent='';}});
    archive.addEventListener('click',async()=>{
     if(ps2ExportBusy||running||contentRunning||systemRunning||state.system?.busy||state.transfer?.busy)return;
     ps2ExportBusy=true;archive.disabled=true;let removed='';
     try{
      if(!revision){
       const response=await api('/api/v1/ps2/cards/file?name='+encodeURIComponent(card.name));
       const bytes=new Uint8Array(await response.arrayBuffer());
       if(!bytes.length||bytes.length>72*1024*1024||(!card.folder&&bytes.length!==card.bytes))throw Error('disk');
       revision=sha256(bytes);
       archive.textContent=pt?'Confirmar remoção':es?'Confirmar retirada':'Confirm removal';
       cancelArchive.hidden=false;
       note.textContent=(pt?'Remover da lista e guardar backup recuperável: ':es?'Retirar de la lista y guardar copia recuperable: ':'Remove from list and retain recoverable backup: ')+card.name;
       return;
      }
      const result=await(await api('/api/v1/ps2/cards/archive?name='+encodeURIComponent(card.name)+'&revision='+revision,{method:'POST'})).json();
      removed=result.backup;reset();
     }catch(error){reset();note.textContent=ps2EditError(error);}
     finally{ps2ExportBusy=false;archive.disabled=false;}
     if(removed){
      await openPs2Cards('manage');
      note.textContent=(pt?'Cartão removido. Para recuperar, copie o cartão de volta à pasta memcards. Backup: ':es?'Tarjeta retirada. Para recuperar, vuelve a copiarla a memcards. Copia: ':'Card removed. To recover, copy the card back to memcards. Backup: ')+removed;
     }
    });
    actions.append(archive,cancelArchive);
   }
   item.append(label,actions,panel);list.append(item);
  }
  if(!list.children.length)note.textContent=pt?'Nenhum cartão PS2 compatível.':es?'No hay tarjetas PS2 compatibles.':'No compatible PS2 cards.';
 }catch(error){note.textContent=libraryReason(error);}
 finally{ps2ExportBusy=false;render();}
}
for(const [id,mode] of [['ps2-wizard-import','import'],['ps2-wizard-export','export'],['ps2-cards-list','manage']]){
 $(id).textContent=ps2WizardWords[mode];$(id).addEventListener('click',()=>openPs2Cards(mode,true));
}
$('ps2-step-one').textContent=pt?'Memory cards':es?'Tarjetas de memoria':'Memory cards';
$('ps2-cards-list').textContent=pt?'Gerenciar memory cards':es?'Gestionar tarjetas':'Manage memory cards';
const ps2Accept={ps2bios:'.bin,.rom',psxbios:'.bin,.pce',ps2card:'.ps2,.mcr,.mcd,.mc2,.bin,.zip',ps2hdd:'.raw',ps2usb:'.raw,.img,.bin'};
$('ps2-import-kind').addEventListener('change',()=>{$('ps2-import-file').accept=ps2Accept[$('ps2-import-kind').value]||'';$('ps2-import-file').value='';$('ps2-picked').textContent='';clearPs2Notice();render();});
$('ps2-import-file').addEventListener('change',()=>{clearPs2Notice();picked('ps2-picked','ps2-import-file');});
$('ps2-import-send').addEventListener('click',async()=>{
 const s=state.content||{},target=ps2Target(),file=$('ps2-import-file').files[0];
 if(!file||running||contentRunning||systemRunning||state.system?.busy||state.transfer?.busy||(s.id&&s.phase!=='complete'&&s.tag!==target.tag))return;
 contentRunning=true;stopped=false;rates=[];$('ps2-import-note').textContent='';render();
 try{const name=target.tag==='ps2card'?file.name.replace(/\.(mcd|mc2|mcr|bin)$/i,'.ps2'):file.name;await sendFile(file,name,target);if(target.tag==='ps2bios'&&state.ps2_setup?.active_bios!==name)throw Error('bios_activation');
 $('ps2-import-note').textContent=target.tag==='ps2bios'?(pt?'BIOS importada e ativada.':es?'BIOS importada y activada.':'BIOS imported and activated.'):(pt?'Importação concluída.':es?'Importación completada.':'Import complete.');$('ps2-import-file').value='';$('ps2-picked').textContent='';}
 catch(error){$('ps2-import-note').textContent=error.message==='bios_activation'?(pt?'BIOS recebida, mas a ativação não foi confirmada.':es?'BIOS recibida; activación no confirmada.':'BIOS received, but activation was not confirmed.'):libraryReason(error);}
 finally{contentRunning=false;currentXHR=null;$('ps2-import-rate').textContent='';$('ps2-import-eta').textContent='';try{await refresh();}catch{}render();}
});
for(const action of ['pause','discard'])$('ps2-import-'+action).addEventListener('click',()=>{const s=state.content||{};if(Object.hasOwn(ps2Accept,s.tag)||s.tag?.startsWith('ps2edit:'))control(action,{...ps2Target('ps2card'),tag:s.tag});});
const systemWords=pt?{
 keysTitle:'Importar chaves',firmware:'Importar firmware',keysHelp:'ZIP ou prod.keys / title.keys. Máximo de 4 MiB por arquivo de chaves.',
 firmwareHelp:'ZIP ou arquivos NCA extraídos. A versão será verificada antes de instalar.',folder:'Ou escolha uma pasta extraída',send:'Enviar e revisar',confirm:'Confirmar instalação',cancel:'Cancelar e apagar importação',accept:'Entendo e aceito os avisos.',
 keysName:'Chaves do Nintendo Switch',firmwareName:'Firmware do Nintendo Switch',have:'Instalado',lack:'Falta enviar',systemIntro:'Tudo é verificado antes de instalar. Os arquivos atuais ficam até você confirmar.',pick:'Selecionar arquivos',drop:'ou arraste-os para cá',
 installed:'Instalado',selected:'Selecionado',generation:'Geração das chaves (índice)',required:'Geração exigida pelo firmware',ready:'Arquivos validados. Revise as versões e confirme.',review:'Revise as versões e confirme.',
 firmware_downgrade:'O firmware selecionado é anterior ao instalado.',keys_downgrade:'As novas chaves perdem gerações disponíveis nas chaves instaladas.',keys_firmware_old:'As chaves podem não abrir o firmware instalado. Continuar pode deixá-lo inutilizável.',keys_unknown:'Não foi possível verificar a geração das chaves.',installed_unknown:'Não foi possível verificar o firmware instalado.',firmware_games_removed:'Arquivos de jogo encontrados no pacote de firmware foram deixados de fora. Só o firmware será instalado.',firmware_keys_older:'Este firmware é mais novo que suas chaves. Ele será instalado e os jogos vão rodar, mas parte do firmware não poderá ser lida até você importar chaves mais novas.',
 receiving:'Recebendo arquivos',extracting:'Extraindo ZIP',validating:'Validando arquivos',prepare_pending:'Aguardando validação',commit_pending:'Aguardando instalação',publishing:'Instalando',complete:'Instalação concluída',failed:'A importação falhou; os dados anteriores foram preservados.',idle:'Escolha arquivos para importar.',
 archive:'O ZIP está danificado ou não é compatível.',archive_unsafe:'O ZIP contém caminhos perigosos, links ou arquivos criptografados.',archive_limit:'O arquivo ultrapassa os limites de tamanho ou quantidade.',file_limit:'Quantidade de arquivos inválida.',file:'Use somente ZIP ou os arquivos correspondentes, sem misturá-los.',keys:'Arquivo de chaves inválido.',keys_header:'Falta uma header_key válida em prod.keys.',keys_limit:'Cada arquivo de chaves deve ter no máximo 4 MiB.',firmware_keys:'As chaves instaladas não conseguem ler o firmware. Importe chaves compatíveis primeiro.',firmware_keys_newer:'Este firmware é mais novo que as chaves instaladas. Importe primeiro um prod.keys de um console com este firmware ou mais recente.',firmware_incomplete:'Firmware incompleto: falta SystemVersion ou MiiEdit.',firmware_game:'Este pacote contém arquivos de jogo.',firmware_duplicate:'O pacote contém nomes ou versões duplicados.',firmware_version:'Não foi possível verificar uma versão de firmware NX válida.',confirm_warnings:'Aceite os avisos antes de instalar.',recovery:'A importação interrompida não pôde ser recuperada. Apague-a e selecione os arquivos novamente.'
}:es?{
 keysTitle:'Importar claves',firmware:'Importar firmware',keysHelp:'ZIP o prod.keys / title.keys. Máximo de 4 MiB por archivo de claves.',
 firmwareHelp:'ZIP o archivos NCA extraídos. La versión se comprobará antes de instalar.',folder:'O elige una carpeta extraída',send:'Subir y revisar',confirm:'Confirmar instalación',cancel:'Cancelar y eliminar importación',accept:'Entiendo y acepto las advertencias.',
 keysName:'Claves de Nintendo Switch',firmwareName:'Firmware de Nintendo Switch',have:'Instalado',lack:'Falta enviar',systemIntro:'Todo se comprueba antes de instalar. Tus archivos actuales se conservan hasta que confirmes.',pick:'Seleccionar archivos',drop:'o arrástralos aquí',
 installed:'Instalado',selected:'Seleccionado',generation:'Generación de claves (índice)',required:'Generación requerida por el firmware',ready:'Archivos validados. Revisa las versiones y confirma.',review:'Revisa las versiones y confirma.',
 firmware_downgrade:'El firmware seleccionado es anterior al instalado.',keys_downgrade:'Las nuevas claves pierden generaciones disponibles en las instaladas.',keys_firmware_old:'Las claves podrían no abrir el firmware instalado. Continuar puede dejarlo inutilizable.',keys_unknown:'No se pudo verificar la generación de las claves.',installed_unknown:'No se pudo verificar el firmware instalado.',firmware_games_removed:'Se quitaron archivos de juego que venían en el paquete de firmware. Solo se instalará el firmware.',firmware_keys_older:'Este firmware es más nuevo que tus claves. Se instalará y los juegos funcionarán, pero parte del firmware no se podrá leer hasta que importes claves más nuevas.',
 receiving:'Recibiendo archivos',extracting:'Extrayendo ZIP',validating:'Validando archivos',prepare_pending:'Esperando validación',commit_pending:'Esperando instalación',publishing:'Instalando',complete:'Instalación completada',failed:'La importación falló; se conservaron los datos anteriores.',idle:'Selecciona archivos para importar.',
 archive:'El ZIP está dañado o no es compatible.',archive_unsafe:'El ZIP contiene rutas peligrosas, enlaces o archivos cifrados.',archive_limit:'El archivo supera los límites de tamaño o cantidad.',file_limit:'Cantidad de archivos no válida.',file:'Usa solo ZIP o los archivos correspondientes, sin mezclarlos.',keys:'Archivo de claves no válido.',keys_header:'Falta una header_key válida en prod.keys.',keys_limit:'Cada archivo de claves debe ocupar como máximo 4 MiB.',firmware_keys:'Las claves instaladas no pueden leer el firmware. Importa antes claves compatibles.',firmware_keys_newer:'Este firmware es más nuevo que las claves instaladas. Importa antes un prod.keys de una consola con este firmware o uno más reciente.',firmware_incomplete:'Firmware incompleto: falta SystemVersion o MiiEdit.',firmware_game:'El paquete contiene archivos de juego.',firmware_duplicate:'El paquete contiene nombres o versiones duplicados.',firmware_version:'No se pudo verificar una versión de firmware NX válida.',confirm_warnings:'Acepta las advertencias antes de instalar.',recovery:'No se pudo recuperar la importación interrumpida. Elimínala y vuelve a seleccionar los archivos.'
}:{
 keysTitle:'Import keys',firmware:'Import firmware',keysHelp:'ZIP or prod.keys / title.keys. Maximum 4 MiB per key file.',firmwareHelp:'ZIP or extracted NCA files. The version is checked before installation.',folder:'Or choose an extracted folder',send:'Upload and review',confirm:'Confirm installation',cancel:'Cancel and discard import',accept:'I understand and accept these warnings.',
 keysName:'Nintendo Switch keys',firmwareName:'Nintendo Switch firmware',have:'Installed',lack:'Missing',systemIntro:'Everything is checked before installing. Your current files stay until you confirm.',pick:'Choose files',drop:'or drop them here',
 installed:'Installed',selected:'Selected',generation:'Key generation (index)',required:'Firmware required generation',ready:'Files validated. Review versions and confirm.',review:'Review versions and confirm.',firmware_downgrade:'The selected firmware is older than the installed firmware.',keys_downgrade:'The new keys lose generations present in the installed keys.',keys_firmware_old:'These keys may not open the installed firmware. Continuing may make it unusable.',keys_unknown:'The key generation could not be verified.',installed_unknown:'The installed firmware could not be verified.',firmware_games_removed:'Game files found in the firmware package were left out. Only the firmware will be installed.',firmware_keys_older:'This firmware is newer than your keys. It will install and games will run, but part of the firmware stays unreadable until you import newer keys.',
 receiving:'Receiving files',extracting:'Extracting ZIP',validating:'Validating files',prepare_pending:'Waiting for validation',commit_pending:'Waiting for installation',publishing:'Installing',complete:'Installation complete',failed:'Import failed; previous data was preserved.',idle:'Choose files to import.',archive:'The ZIP is damaged or unsupported.',archive_unsafe:'The ZIP contains unsafe paths, links or encrypted entries.',archive_limit:'The size or file count limit was exceeded.',file_limit:'Invalid file count.',file:'Use only a ZIP or the appropriate loose files, without mixing formats.',keys:'Invalid key file.',keys_header:'A valid header_key is required in prod.keys.',keys_limit:'Each key file must be at most 4 MiB.',firmware_keys:'Installed keys cannot read this firmware. Import compatible keys first.',firmware_keys_newer:'This firmware is newer than the installed keys. Import a prod.keys from a console on this firmware or a later one first.',firmware_incomplete:'Incomplete firmware: SystemVersion or MiiEdit is missing.',firmware_game:'The package contains game files.',firmware_duplicate:'The package contains duplicate names or versions.',firmware_version:'A valid NX firmware version could not be verified.',confirm_warnings:'Accept warnings before installing.',recovery:'The interrupted import could not be recovered. Discard it and select the files again.'};
for(const [id,text]of Object.entries({'keys-title':systemWords.keysTitle,'firmware-title':systemWords.firmware,'keys-help':systemWords.keysHelp,'firmware-help':systemWords.firmwareHelp,
 'firmware-folder-label':systemWords.folder,'keys-send':systemWords.send,'firmware-send':systemWords.send,'system-confirm':systemWords.confirm,'system-cancel':systemWords.cancel,'system-warning-label':systemWords.accept,
 'system-intro':systemWords.systemIntro,'keys-pick':systemWords.pick,'firmware-pick':systemWords.pick,'keys-drop':systemWords.drop,'firmware-drop':systemWords.drop}))$(id).textContent=text;
function systemReason(error){return systemWords[error.message]||words[error.message]||systemWords.failed;}
function renderSystem(){
 const s=state.system||{},r=s.review||{},warnings=r.warnings||[];
 const supported=!!state.system_supported,logs=!!state.logs?.supported;
 const onSwitch=switchPanes.includes(systemPane);
 for(const kind of [...switchPanes,'ps2','profile','logs'])$('cat-'+kind).ariaSelected=String(kind===systemPane);
 $('cat-switch').ariaSelected=String(onSwitch);$('cat-switch').hidden=!supported&&!state.amiibo;$('switch-nav').hidden=!onSwitch||$('cat-switch').hidden;
 $('cat-keys').hidden=$('cat-firmware').hidden=!supported;$('cat-amiibo').hidden=!state.amiibo;$('cat-logs').hidden=!logs;
 $('view-amiibo').hidden=!session||!state.amiibo||systemPane!=='amiibo';
 const setup=state.switch_setup||{},have=systemPane==='firmware'?setup.firmware:setup.keys;
 $('system-title').textContent=systemPane==='firmware'?systemWords.firmwareName:systemWords.keysName;
 $('system-state').hidden=!setup.known;$('system-state').className='state '+(have?'ok':'missing');
 $('system-state').textContent=have?systemWords.have:systemWords.lack;
 $('keys-pane').hidden=systemPane!=='keys';$('firmware-pane').hidden=systemPane!=='firmware';
 $('system-upload').hidden=!session||!supported||!['keys','firmware'].includes(systemPane);
 $('tab-system').hidden=!supported&&!logs&&!state.ps2_card_export&&!state.amiibo&&!state.profiles;
 if(!supported){if($('tab-system').hidden&&!$('view-system').hidden)choose(tabs,'tab-games');return;}
 for(const kind of ['keys','firmware'])$(kind+'-send').disabled=running||systemRunning||state.transfer?.busy||!s.available||(s.busy&&s.kind!==kind)||!['idle','receiving','complete'].includes(s.phase);
 const job=s.phase==='complete'&&!systemRunning?{}:s;
 $('system-job').textContent=(systemWords[job.phase]||systemWords.idle)+(job.count?' · '+(job.completed||0)+' / '+job.count:'')+(job.error?'\n'+systemReason(Error(job.error)):'');
 const f=job.file||{};$('system-progress').value=f.length?Math.min(1,(f.received||0)/f.length):0;$('system-percent').textContent=percent(f.received||0,f.length);
 $('system-review').hidden=s.phase!=='review';
 if(s.phase!=='review')systemReviewId='';
 if(s.phase==='review'){
  if(systemReviewId!==s.id){systemReviewId=s.id;$('system-warning-accept').checked=false;}
  const gen=value=>value>=0?'0x'+value.toString(16).padStart(2,'0'):'—';
  $('system-versions').textContent=systemWords.installed+': '+(r.installed_firmware||'—')+'\n'+systemWords.selected+': '+(r.incoming_firmware||'—')+
    '\n'+systemWords.generation+': '+gen(r.installed_generation)+' → '+gen(r.incoming_generation)+'\n'+systemWords.required+': '+gen(r.required_generation);
  $('system-warnings').textContent=warnings.map(w=>systemWords[w]||systemWords.keys_unknown).join('\n');
  $('system-warning-row').hidden=!warnings.length;$('system-confirm').disabled=!!warnings.length&&!$('system-warning-accept').checked;
 }
 $('system-cancel').disabled=!s.id||s.phase==='complete'||s.phase==='publishing'||s.phase==='commit_pending';
 $('system-cancel').hidden=$('system-cancel').disabled;
 $('system-panel').hidden=!systemRunning&&!job.error&&!(s.id&&s.phase!=='complete');
}
async function sendSystem(kind){
 if(running||systemRunning)return;
 const folder=kind==='firmware'?Array.from($('firmware-folder').files):[];
 const files=(folder.length?folder:Array.from($(kind+'-files').files)).filter(f=>!folder.length||f.name.toLowerCase().endsWith('.nca'));
 if(!files.length){$('message').textContent=words.choose;return;}
 const zip=files.length===1&&files[0].name.toLowerCase().endsWith('.zip'),format=zip?'zip':'files';
 if(!zip&&files.some(f=>kind==='keys'?!['prod.keys','title.keys'].includes(f.name.toLowerCase()):!f.name.toLowerCase().endsWith('.nca'))){$('message').textContent=systemWords.file;return;}
 if(new Set(files.map(f=>f.name.toLowerCase())).size!==files.length){$('message').textContent=systemWords.firmware_duplicate;return;}
 systemRunning=true;stopped=false;$('message').textContent='';render();
 try{
  await refresh();let s=state.system;
  if(!s.id||s.phase==='complete'){
   await api('/api/v1/system/jobs',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({kind,format,count:files.length})});await refresh();s=state.system;
  }
  if(s.kind!==kind||s.format!==format||s.count!==files.length||s.phase!=='receiving')throw Error('same');
  const job='/api/v1/system/jobs/'+s.id;
  for(const file of files){
   if(stopped)throw Error('paused');const signature=await fingerprint(file);await refresh();s=state.system;
   const done=(s.files||[]).find(f=>f.name===file.name.toLowerCase());
   if(done){if(done.length!==file.size||done.fingerprint!==signature)throw Error('same');continue;}
   let f=s.file||{},url;
   if(f.id&&f.phase!=='complete'){
    if(f.name!==file.name.toLowerCase()||f.fingerprint!==signature||f.length!==file.size)throw Error('same');
    url='/api/v1/system/files/'+f.id;
   }else{
    const created=await api(job+'/files',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({name:file.name.toLowerCase(),length:file.size,fingerprint:signature})});
    url=created.headers.get('Location');
   }
   let offset=Number((await api(url,{method:'HEAD'})).headers.get('Upload-Offset')),attempts=0;
   while(offset<file.size){
    if(stopped)throw Error('paused');const before=offset;
    try{offset=await patch(url,offset,file.slice(offset,Math.min(file.size,offset+chunk)));
     if(!Number.isSafeInteger(offset)||offset<=before||offset>file.size)throw Error('offset');attempts=0;
    }catch(error){if(stopped||!['interrupted','offset'].includes(error.message)||attempts++>=5)throw error;
     await delay(Math.min(3000,250*2**attempts));offset=Number((await api(url,{method:'HEAD'})).headers.get('Upload-Offset'));}
   }
   await api(url+'/finish',{method:'POST'});
  }
  await api(job+'/prepare',{method:'POST'});await refresh();
 }catch(error){$('message').textContent=systemReason(error);}finally{systemRunning=false;currentXHR=null;try{await refresh();}catch{}render();}
}
$('keys-send').addEventListener('click',()=>sendSystem('keys'));$('firmware-send').addEventListener('click',()=>sendSystem('firmware'));
$('keys-files').addEventListener('change',()=>picked('keys-picked','keys-files'));
$('firmware-files').addEventListener('change',()=>{$('firmware-folder').value='';picked('firmware-picked','firmware-files');});
$('firmware-folder').addEventListener('change',()=>{$('firmware-files').value='';picked('firmware-picked','firmware-folder');});
$('system-warning-accept').addEventListener('change',renderSystem);
$('system-confirm').addEventListener('click',async()=>{try{
 await api('/api/v1/system/jobs/'+state.system.id+'/confirm',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({accept_warnings:$('system-warning-accept').checked})});await refresh();
 }catch(error){$('message').textContent=systemReason(error);}});
$('system-cancel').addEventListener('click',async()=>{
 stopped=true;if(currentXHR)currentXHR.abort();
 try{for(let retry=0;;retry++)try{await api('/api/v1/system/jobs/'+state.system.id,{method:'DELETE'});break;}
 catch(error){if(error.message!=='busy'||retry>=30)throw error;await delay(100);}
 systemReviewId='';$('message').textContent='';await refresh();}catch(error){$('message').textContent=systemReason(error);}
});

// Export logs to a file download; never fetch multi-GiB archives into a browser Blob. The
// download starts with the export and follows it while it compresses; the link stays for a retry.
let logsWaiting=false,logsRequesting=false;
const logWords=pt?{title:'Logs e capturas',help:'Baixe toda a pasta de logs, incluindo as capturas gráficas, em um arquivo comprimido .tar.zst. Mantenha o Arara na biblioteca.',
 download:'Comprimir e baixar logs',cancel:'Cancelar',save:'Salvar arquivo',scanning:'Preparando arquivos…',compressing:'Comprimindo e enviando',ready:'Arquivo pronto. Se o download não começar, clique em Salvar arquivo.',cancelled:'Compressão cancelada.',failed:'Não foi possível preparar os logs. Os originais foram preservados.',space:'Não há espaço livre suficiente para preparar o arquivo.',read:'Um arquivo de log mudou ou não pôde ser lido. Tente novamente.',saving:'Iniciando download…'}:es?{
 title:'Logs y capturas',help:'Descarga toda la carpeta de logs, incluidas las capturas gráficas, en un archivo comprimido .tar.zst. Mantén Arara en la biblioteca.',
 download:'Comprimir y descargar logs',cancel:'Cancelar',save:'Guardar archivo',scanning:'Preparando archivos…',compressing:'Comprimiendo y enviando',ready:'Archivo listo. Si no empieza la descarga, pulsa Guardar archivo.',cancelled:'Compresión cancelada.',failed:'No se pudieron preparar los logs. Los originales se conservan.',space:'No hay espacio libre suficiente para preparar el archivo.',read:'Un archivo de log cambió o no se pudo leer. Vuelve a intentarlo.',saving:'Iniciando descarga…'}:{
 title:'Logs and captures',help:'Download the entire log folder, including graphics captures, as a compressed .tar.zst file. Keep Arara in the library.',
 download:'Compress and download logs',cancel:'Cancel',save:'Save file',scanning:'Preparing files…',compressing:'Compressing and sending',ready:'Archive ready. If downloading does not start, click Save file.',cancelled:'Compression cancelled.',failed:'Could not prepare logs. Original files were preserved.',space:'Not enough free space to prepare the archive.',read:'A log file changed or could not be read. Try again.',saving:'Starting download…'};
$('logs-title').textContent=logWords.title;$('logs-help').textContent=logWords.help;
$('logs-download').textContent=logWords.download;$('logs-cancel').textContent=logWords.cancel;
$('logs-file').textContent=logWords.save;
async function saveLogs(){
 const response=await api('/api/v1/logs/download',{method:'POST'}),data=await response.json();
 if(typeof data.download!=='string'||!/^\/api\/v1\/logs\/archive\?ticket=[0-9a-f]{64}$/.test(data.download)||
    typeof data.filename!=='string'||!/^jadyx-logs-[0-9]{8}-[0-9]{6}\.tar\.zst$/.test(data.filename))throw Error('download');
 const link=$('logs-file');link.href=data.download;link.download=data.filename;link.hidden=false;link.click();
}
function renderLogs(){
 const s=state.logs||{};$('log-export').hidden=!session||!s.supported||systemPane!=='logs';
 if(!session||!s.supported)return;
 $('logs-download').disabled=!!s.busy||logsRequesting;$('logs-cancel').hidden=!s.busy;
 $('logs-progress').hidden=s.phase!=='compressing';
 $('logs-progress').value=s.total?Math.min(1,s.processed/s.total):0;
 $('logs-status').textContent=s.phase==='compressing'?logWords.compressing+' · '+size(s.processed||0)+' / '+size(s.total||0)+' · '+size(s.compressed||0):
  s.phase==='failed'?(logWords[s.error]||logWords.failed):(logWords[s.phase]||'');
 if(!s.busy&&s.phase!=='ready')$('logs-file').hidden=true;
 if(logsWaiting&&s.phase==='ready'){
  logsWaiting=false;logsRequesting=true;
  saveLogs().catch(()=>{$('logs-status').textContent=logWords.failed;}).finally(()=>{logsRequesting=false;$('logs-download').disabled=false;});
 }
 if(s.phase==='failed'||s.phase==='cancelled')logsWaiting=false;
}
$('logs-download').addEventListener('click',async()=>{
 logsRequesting=true;$('logs-download').disabled=true;$('logs-file').hidden=true;
 try{await api('/api/v1/logs/export',{method:'POST'});
  try{await saveLogs();}catch{logsWaiting=true;}
  await refresh();}
 catch(error){$('logs-status').textContent=logWords[error.message]||logWords.failed;}
 finally{logsRequesting=false;$('logs-download').disabled=!!state.logs?.busy;}
});
$('logs-cancel').addEventListener('click',async()=>{
 logsWaiting=false;try{await api('/api/v1/logs/export',{method:'DELETE'});await refresh();}
 catch{$('logs-status').textContent=logWords.failed;}
});

// Guided app update: while Arara offers one, the page opens on its steps. The ticket is fetched
// ahead of the click (it lives two minutes and serves once) so the download and the Device Portal
// tab both start inside the click, where browsers still allow opening a tab.
const uw=pt?{kicker:'Atualização do Arara',title:'Atualizar Arara',preparing:'Preparando o pacote verificado…',verified:'Assinatura verificada',
 s1:'Conecte o navegador',s1b:'Feito: este navegador está conectado ao console.',s2:'Baixe e instale',s2b:'O pacote é baixado e o Xbox Device Portal se abre em outra aba.',
 go:'Baixar e instalar',again:'Baixar de novo',s3:'Conclua no Device Portal',
 s3b:'Se aparecer um aviso de certificado, escolha Avançado → Continuar. Depois Add → escolha o arquivo baixado → Next → Install.',portal:'Abrir Device Portal',
 keep:'Não desinstale o Arara: isso apaga seus saves e configurações. Instale por cima.',skip:'Ir para o conteúdo',
 installing:'Instalando a atualização',installingb:'O Arara fechou para ser instalado. Quando o Device Portal terminar, abra-o no console: ele confirmará a nova versão.',
 reconnect:'Conectar de novo',banner:'Atualização do Arara pronta',bannerb:'Instale-a por cima pelo Xbox Device Portal.',open:'Ver passos',
 busy:'Aguarde o fim das transferências ativas.',verify_in_app:'Abra Atualizações no console e verifique o pacote de novo.',failed:'Não foi possível preparar o pacote. Tente de novo.'}
:es?{kicker:'Actualización de Arara',title:'Actualizar Arara',preparing:'Preparando el paquete verificado…',verified:'Firma verificada',
 s1:'Conecta el navegador',s1b:'Hecho: este navegador está conectado a la consola.',s2:'Descarga e instala',s2b:'Se descarga el paquete y se abre Xbox Device Portal en otra pestaña.',
 go:'Descargar e instalar',again:'Descargar de nuevo',s3:'Termina en Device Portal',
 s3b:'Si avisa del certificado, elige Avanzado → Continuar. Luego Add → elige el archivo descargado → Next → Install.',portal:'Abrir Device Portal',
 keep:'No desinstales Arara: borraría tus partidas y ajustes. Instala encima.',skip:'Ir al contenido',
 installing:'Instalando la actualización',installingb:'Arara se cerró para instalarse. Cuando Device Portal termine, ábrelo en la consola: confirmará la versión nueva.',
 reconnect:'Conectar de nuevo',banner:'Actualización de Arara lista',bannerb:'Instálala encima desde Xbox Device Portal.',open:'Ver pasos',
 busy:'Espera a que terminen las transferencias activas.',verify_in_app:'Abre Actualizaciones en la consola y vuelve a verificar el paquete.',failed:'No se pudo preparar el paquete. Inténtalo de nuevo.'}
:{kicker:'Arara update',title:'Update Arara',preparing:'Preparing the verified package…',verified:'Signature verified',
 s1:'Connect the browser',s1b:'Done: this browser is connected to the console.',s2:'Download and install',s2b:'The package downloads and Xbox Device Portal opens in another tab.',
 go:'Download and install',again:'Download again',s3:'Finish in Device Portal',
 s3b:'If it warns about the certificate, choose Advanced → Continue. Then Add → choose the downloaded file → Next → Install.',portal:'Open Device Portal',
 keep:'Do not uninstall Arara: that deletes your saves and settings. Install over it.',skip:'Go to content',
 installing:'Installing the update',installingb:'Arara closed to be installed. When Device Portal finishes, open it on the console: it confirms the new version.',
 reconnect:'Connect again',banner:'Arara update ready',bannerb:'Install it over Arara from Xbox Device Portal.',open:'View steps',
 busy:'Wait for active transfers to finish.',verify_in_app:'Open Updates on the console and verify the package again.',failed:'Could not prepare the package. Try again.'};
for(const [id,key]of [['update-kicker','kicker'],['update-title','title'],['update-verified','verified'],['update-s1','s1'],['update-s1b','s1b'],['update-s2','s2'],
 ['update-s2b','s2b'],['update-s3','s3'],['update-s3b','s3b'],['update-portal-label','portal'],['update-keep','keep'],['update-skip','skip'],
 ['update-installing-title','installing'],['update-installing-body','installingb'],['update-reconnect','reconnect'],['update-banner-title','banner'],
 ['update-banner-body','bannerb'],['update-banner-open','open'],['update-go','go']])$(id).textContent=uw[key];
const portalUrl=location.hostname?'https://'+location.hostname+':11443':'';
if(portalUrl)$('update-portal').href=portalUrl;
let ticket=null,ticketAt=0,ticketing=false,ticketError='',release=null,updateDismissed=false,updateStarted=false,updateGone=false,failures=0;
async function fetchTicket(){
 ticketing=true;
 try{
  const data=await (await api('/api/v1/update/download',{method:'POST'})).json();
  // Keep the navigation same-origin even if a future server response is malformed.
  if(typeof data.download!=='string'||!/^\/api\/v1\/update\/package\?ticket=[0-9a-f]{64}$/.test(data.download)||
     typeof data.filename!=='string'||!/^Jadyx_[0-9]+\.[0-9]+\.[0-9]+\.[0-9]+_x64\.appx$/.test(data.filename))throw Error('failed');
  ticket=release=data;ticketError='';
 }catch(error){ticket=null;ticketError=error.message==='lost'?'':(uw[error.message]||uw.failed);}
 finally{ticketAt=Date.now();ticketing=false;renderUpdate();}
}
function renderUpdate(){
 const offered=updateGone||!!(session&&state.update?.offered);
 document.body.classList.toggle('updating',offered&&!updateDismissed);
 $('update-banner').hidden=!offered||!updateDismissed||updateGone;
 if(!offered)return;
 const age=Date.now()-ticketAt;
 if(session&&!updateGone&&!updateDismissed&&!ticketing&&(ticket?age>90000:age>(ticketError?5000:0)))fetchTicket();
 $('update-title').textContent=release?'Arara '+release.version:uw.title;
 $('update-meta').textContent=ticketError&&!ticket?ticketError:release?release.filename+' · '+size(release.size):uw.preparing;
 $('update-badge').hidden=!release;
 $('update-go').disabled=!ticket;$('update-go').textContent=updateStarted?uw.again:uw.go;
 $('update-go').classList.toggle('primary',!updateStarted);
 $('update-step-2').className=updateStarted?'done':'now';$('update-step-3').className=updateStarted?'now':'';
 $('update-steps').hidden=$('update-skip').hidden=updateGone;$('update-installing').hidden=!updateGone;
}
$('update-go').addEventListener('click',()=>{
 if(!ticket)return;
 const link=$('update-package');link.href=ticket.download;link.download=ticket.filename;link.click();
 if(portalUrl)window.open(portalUrl,'_blank','noopener');
 updateStarted=true;ticket=null;ticketAt=0;renderUpdate();
});
$('update-skip').addEventListener('click',()=>{updateDismissed=true;renderUpdate();scrollTo(0,0);});
$('update-banner-open').addEventListener('click',()=>{updateDismissed=false;renderUpdate();scrollTo(0,0);});
$('update-reconnect').addEventListener('click',()=>location.reload());
</script></body></html>)HTML";

/// Stands in the page for its own version until it is served.
inline constexpr std::string_view PageVersionMark = "@@PAGE_VERSION@@";
/// A hash of the page text: it changes only when the page does, not with every app version.
inline const std::string& PageVersion() {
    static const std::string version = [] {
        std::uint64_t hash = 14695981039346656037ULL; // FNV-1a
        for (const unsigned char c : Page) { hash ^= c; hash *= 1099511628211ULL; }
        constexpr char hex[] = "0123456789abcdef";
        std::string text(16, '0');
        for (int i = 15; i >= 0; --i, hash >>= 4) text[static_cast<std::size_t>(i)] = hex[hash & 15];
        return text;
    }();
    return version;
}
/// The page as served: it carries its version so a tab left open on an older one, still
/// polling a newer console, can notice and reload itself.
inline const std::string& ServedPage() {
    static const std::string page = [] {
        std::string text{Page};
        if (const auto at = text.find(PageVersionMark); at != std::string::npos)
            text.replace(at, PageVersionMark.size(), PageVersion());
        return text;
    }();
    return page;
}
}
