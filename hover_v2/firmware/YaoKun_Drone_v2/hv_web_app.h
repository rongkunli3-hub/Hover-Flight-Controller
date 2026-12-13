/**
 * @file hv_web_app.h
 * @brief 悬停控制台网页（由 tools/embed_web.py 自动生成，请勿手改）
 *
 * 源文件：web/controller.html
 * 修改流程：改 HTML -> 运行 python tools/embed_web.py -> 重新编译
 */
#ifndef HV_WEB_APP_H_
#define HV_WEB_APP_H_

#include <Arduino.h>

static const char kHvAppHtml[] PROGMEM = R"HVAPPHTML(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
<meta name="theme-color" content="#101214">
<title>悬停控制台 · YaoKun Drone v2</title>
<style>
  :root{
    --bg:#101214;
    --panel:#171a1e;
    --panel-2:#121518;
    --line:#272c32;
    --txt:#e9e6df;
    --dim:#8c9198;
    --accent:#e0a84e;
    --accent-2:#f0c06a;
    --ok:#6fbf8f;
    --warn:#e0a84e;
    --bad:#d96d6d;
    --shadow:0 8px 22px rgba(0,0,0,.45);
    --r:10px;
    --mono:ui-monospace,"SF Mono",Consolas,"Roboto Mono",monospace;
  }
  *{box-sizing:border-box;min-width:0}
  html{color-scheme:dark;touch-action:manipulation}
  html,body{height:100%;max-width:100%;overflow-x:hidden}
  body{
    margin:0;background:radial-gradient(1000px 520px at 18% -12%,#1b2024 0%,var(--bg) 58%);
    color:var(--txt);font:15px/1.6 -apple-system,"Segoe UI",Roboto,"Helvetica Neue","PingFang SC","Microsoft YaHei",sans-serif;
    -webkit-user-select:none;user-select:none;overscroll-behavior:none;
  }
  .app{max-width:1640px;margin:0 auto;padding:16px 18px 30px}
  header{display:flex;align-items:center;gap:14px;flex-wrap:wrap;margin-bottom:14px}
  .brand{display:flex;align-items:center;gap:10px;font-weight:700;letter-spacing:.3px}
  .logo{width:30px;height:30px;border-radius:8px;background:#1e1a12;border:1px solid #4a3a1c;
    color:var(--accent);display:grid;place-items:center;font-size:15px;font-weight:700}
  .sub{color:var(--dim);font-size:12px;font-weight:500}
  .spacer{flex:1}
  .pill{display:inline-flex;align-items:center;gap:7px;padding:6px 13px;border-radius:999px;
    background:var(--panel);border:1px solid var(--line);font-size:12.5px;color:var(--dim);white-space:nowrap}
  .dot{width:8px;height:8px;border-radius:50%;background:var(--dim);box-shadow:0 0 0 3px rgba(125,141,163,.12)}
  .dot.on{background:var(--ok);box-shadow:0 0 0 3px rgba(52,211,153,.15)}
  .dot.warn{background:var(--warn);box-shadow:0 0 0 3px rgba(251,191,36,.15)}
  .dot.bad{background:var(--bad);box-shadow:0 0 0 3px rgba(248,113,113,.15)}

  .grid{display:grid;grid-template-columns:1.25fr 1fr;gap:16px;align-items:start}
  @media (max-width:980px){.grid{grid-template-columns:1fr}}
  .ctrl-wrap{display:grid;grid-template-columns:1fr;gap:18px}
  .side-stack{display:flex;flex-direction:column;gap:16px;min-width:0}
  .bh{margin:0 0 10px;font-size:12.5px;letter-spacing:.4px;color:var(--dim);font-weight:600}
  @media (max-width:560px){
    .app{padding:12px 10px 24px}
    header{gap:8px}
    .pill{font-size:11px;padding:5px 9px}
    .card{padding:12px}
    .modes button{padding:10px 4px;font-size:12px}
    .stats{grid-template-columns:repeat(2,1fr)}
    .legend{gap:6px 12px;justify-content:flex-start}
  }
  .card{background:var(--panel);border:1px solid var(--line);
    border-radius:var(--r);padding:18px;min-width:0;max-width:100%}
  .card h2{margin:0 0 12px;font-size:12.5px;letter-spacing:.4px;color:var(--dim);font-weight:600;text-transform:none}

  .att-wrap{position:relative;width:100%;aspect-ratio:16/10;max-width:780px;margin-inline:auto;
    border-radius:8px;overflow:hidden;
    background:var(--panel-2);border:1px solid var(--line)}
  #att{width:100%;height:100%;display:block}
  .att-hud{position:absolute;inset:auto 8px 8px auto;display:flex;gap:4px;flex-direction:column;align-items:flex-end;max-width:calc(100% - 16px)}
  .chip{padding:3px 8px;border-radius:5px;background:rgba(12,14,16,.85);border:1px solid var(--line);
    font-size:11.5px;color:var(--dim);backdrop-filter:blur(6px)}
  .chip b{color:var(--txt);font-weight:600}

  .stats{display:grid;grid-template-columns:repeat(4,1fr);gap:8px;margin-top:10px}
  .stats-2{grid-template-columns:1fr;margin-top:0;gap:10px}
  .alt-flex{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,.92fr);gap:18px;align-items:stretch}
  @media (max-width:620px){.alt-flex{grid-template-columns:1fr}}
  @media (max-width:560px){.stats{grid-template-columns:repeat(2,1fr)}}
  .stat{background:var(--panel-2);border:1px solid var(--line);border-radius:8px;padding:10px 12px}
  .stat .k{font-size:11.5px;color:var(--dim);letter-spacing:.2px}
  .stat .v{font-size:23px;font-weight:600;font-family:var(--mono);font-variant-numeric:tabular-nums}
  .stat .v small{font-size:11.5px;color:var(--dim);font-weight:500;margin-left:2px}

  .alt-row{display:grid;grid-template-columns:92px 1fr;gap:16px;align-items:stretch}
  .tape{position:relative;height:340px;border-radius:8px;background:var(--panel-2);border:1px solid var(--line);overflow:hidden}
  .tape .tick{position:absolute;left:0;right:0;height:0;border-top:1px solid #262c33}
  .tape .tick span{position:absolute;left:6px;top:-9px;font-size:10px;color:#54657c}
  .tape .fill{position:absolute;left:0;bottom:0;width:100%;background:linear-gradient(180deg,rgba(224,168,78,.45),rgba(224,168,78,.08));
    border-top:1px solid var(--accent);transition:height .08s linear}
  .tape .target{position:absolute;left:0;right:0;height:0;border-top:1px dashed var(--warn);transition:bottom .08s linear}
  .tape .now{position:absolute;left:8px;font-size:12px;font-weight:700;color:var(--accent-2);font-family:var(--mono);
    background:rgba(12,14,16,.85);border:1px solid #3a3428;border-radius:5px;padding:1px 6px;
    transform:translateY(50%);transition:bottom .08s linear;z-index:2}
  .tape-legend{display:flex;flex-direction:column;justify-content:space-between;font-size:12px;color:var(--dim);padding:2px 0}

  .bar{height:6px;border-radius:3px;background:#0c0e10;border:1px solid var(--line);overflow:hidden;margin-top:6px}
  .bar > i{display:block;height:100%;width:0%;background:var(--accent);transition:width .08s linear}
  .bar.hot > i{background:var(--bad)}

  .row{display:flex;gap:8px;flex-wrap:wrap}
  .row.between{justify-content:space-between;align-items:center}
  button{font:inherit;color:var(--txt);background:#1c2025;border:1px solid #2e343b;border-radius:8px;
    padding:9px 13px;cursor:pointer;transition:border-color .12s,background .12s,transform .06s;
    white-space:nowrap;box-shadow:inset 0 1px 0 rgba(255,255,255,.03)}
  button:hover{border-color:#3b434c;background:#20252b}
  button:active{transform:translateY(1px)}
  button:focus-visible,select:focus-visible,input:focus-visible,
  .key:focus-visible,.pbtn:focus-visible{outline:2px solid var(--accent);outline-offset:2px}
  button.primary{background:var(--accent);border-color:var(--accent);color:#1a1408;font-weight:700}
  button.primary:hover{background:var(--accent-2);border-color:var(--accent-2)}
  button.danger{background:#2a1618;border-color:#5a272c;color:#e8a5a5;font-weight:600}
  button.danger:hover{background:#341a1d}
  button.on{background:#16301f;border-color:#2f5c3c;color:#8fd6a8;font-weight:700}
  button:disabled{opacity:.4;cursor:not-allowed}

  .modes{display:grid;grid-template-columns:repeat(3,1fr);gap:9px}
  .modes button{padding:12px 8px;font-size:14px}

  .kbd-row{display:grid;grid-template-columns:minmax(0,1.25fr) minmax(0,1fr);gap:34px;align-items:start}
  .kbd-pair{display:flex;flex-wrap:wrap;gap:36px;justify-content:space-evenly;align-items:flex-start}
  .kbd-block{display:flex;flex-direction:column;align-items:center;gap:9px}
  .kbd-block.kbd-legend{align-items:stretch}
  @media (max-width:820px){
    .kbd-row{grid-template-columns:1fr}
    .kbd-pair{gap:22px}
  }
  .kbd-cap{font-size:12px;letter-spacing:.6px;color:var(--dim);font-weight:600}
  .keypad{display:grid;grid-template-columns:repeat(3,58px);gap:7px;justify-content:center}
  .key{height:58px;border-radius:8px;border:1px solid #2e343b;background:#191d22;display:grid;place-items:center;
    font-weight:600;font-size:16px;color:#a7adb5;
    box-shadow:0 3px 0 #0d0f11,inset 0 1px 0 rgba(255,255,255,.04);
    transition:background .08s,border-color .08s,transform .06s}
  .key.wide{grid-column:span 3;height:40px;font-size:13px;letter-spacing:.5px}
  .key.active{background:var(--accent);color:#1a1408;border-color:var(--accent);
    box-shadow:0 1px 0 #0d0f11,0 0 14px rgba(224,168,78,.35);transform:translateY(2px)}
  .key small{display:block;font-size:10px;font-weight:500;color:inherit;opacity:.7;margin-top:1px}

  .legend{display:grid;grid-template-columns:repeat(3,1fr);gap:10px 24px;
    font-size:12.5px;color:var(--dim);margin-top:0}
  @media (max-width:1100px){.legend{grid-template-columns:repeat(2,1fr)}}
  .legend kbd{display:inline-block;min-width:20px;padding:1px 5px;border-radius:5px;background:#16202b;
    border:1px solid var(--line);color:var(--txt);font:11px/1.6 ui-monospace,Consolas,monospace;text-align:center;margin-right:5px}

  .overlay{position:fixed;inset:0;background:rgba(5,9,13,.86);display:none;place-items:center;z-index:50;backdrop-filter:blur(4px)}
  .overlay.show{display:grid}
  .overlay .box{text-align:center;padding:28px 34px;border:1px solid var(--line);border-radius:18px;background:var(--panel)}
  .overlay h3{margin:0 0 8px;font-size:18px}
  .overlay p{margin:0 0 18px;color:var(--dim)}

  .toast{position:fixed;left:50%;bottom:22px;transform:translateX(-50%) translateY(20px);opacity:0;
    background:#1a1e22;border:1px solid #32383f;border-radius:8px;padding:10px 16px;font-size:13px;
    transition:opacity .22s,transform .22s;pointer-events:none;z-index:60;box-shadow:var(--shadow)}
  .toast.show{opacity:1;transform:translateX(-50%) translateY(0)}
  .toast.bad{border-color:#5b2229;color:#fca5a5}

  .fine{font-size:12px;color:var(--dim);display:flex;align-items:center;gap:6px}
  .divider{height:1px;background:var(--line);margin:12px 0}
  .mini{font-size:12px;color:var(--dim)}
  .val{font-variant-numeric:tabular-nums}
  .motors{display:grid;grid-template-columns:1fr 1fr;gap:8px 16px}
  .motor .mini{display:flex;justify-content:space-between}
  .motor .bar{height:5px;margin-top:3px}

  /* 校准 / 测试 / 外设 */
  .tools-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:12px}
  @media (max-width:900px){.tools-grid{grid-template-columns:repeat(2,1fr)}}
  @media (max-width:600px){.tools-grid{grid-template-columns:1fr}}
  .tool{border:1px solid var(--line);border-radius:8px;padding:14px;background:var(--panel-2)}
  .tool h3{margin:0 0 10px;font-size:12.5px;letter-spacing:.3px;color:var(--dim);font-weight:600}
  .inp{background:#0c0e10;border:1px solid #2e343b;border-radius:6px;padding:7px 9px;color:var(--txt);
    font:13px var(--mono);outline:none;width:72px;text-align:center}
  .inp:focus{border-color:var(--accent)}
  select.inp{background:#0c0e10;color:var(--txt)}
  select.inp option{background:#0c0e10;color:var(--txt)}
  .lbl{font-size:12px;color:var(--dim);display:flex;align-items:center;gap:7px;flex-wrap:wrap}
  .seg{display:flex;gap:6px;flex-wrap:wrap}
  .seg button{flex:1;min-width:80px;padding:8px 6px;font-size:12px}
  .sw{display:flex;align-items:center;gap:8px;font-size:13px;cursor:pointer}
  .sw input{width:16px;height:16px;accent-color:var(--accent)}
  .badge{font-size:11px;padding:2px 8px;border-radius:6px;border:1px solid var(--line);color:var(--dim);
    background:#191d22;white-space:nowrap}
  .badge.on{color:#8fd6a8;border-color:#2f5c3c;background:#12251a}
  .badge.warn{color:#f0c06a;border-color:#5c4a24;background:#221c0e}
  .badge.bad{color:#e8a5a5;border-color:#5a272c;background:#241416}
  .rng{flex:1;min-width:80px;accent-color:var(--accent)}
  .num{font-variant-numeric:tabular-nums;color:var(--txt);font-weight:600}
  .cal-read{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin-top:10px}
  .cal-read > div{background:var(--panel-2);border:1px solid var(--line);border-radius:6px;padding:8px 10px}
  .cal-read .k{display:block;font-size:11px;color:var(--dim)}
  .cal-read b{font-size:18px;font-variant-numeric:tabular-nums}
  .cal-read small{font-size:11px;color:var(--dim);margin-left:2px}
  /* ================= 手机横屏遥控台（虚拟双摇杆） ================= */
  .pad{position:fixed;inset:0;z-index:80;display:none;flex-direction:column;
    background:radial-gradient(1100px 660px at 50% 44%,#17232f 0%,#0b1117 52%,#070a0e 100%);
    touch-action:none;overflow:hidden;
    padding:max(8px,env(safe-area-inset-top)) max(12px,env(safe-area-inset-right))
            max(8px,env(safe-area-inset-bottom)) max(12px,env(safe-area-inset-left))}
  .pad::before{content:"";position:absolute;inset:0;pointer-events:none;
    background-image:linear-gradient(rgba(150,180,215,.045) 1px,transparent 1px),
                     linear-gradient(90deg,rgba(150,180,215,.045) 1px,transparent 1px);
    background-size:64px 64px;
    -webkit-mask-image:radial-gradient(circle at 50% 46%,#000 0%,rgba(0,0,0,.35) 55%,transparent 80%);
    mask-image:radial-gradient(circle at 50% 46%,#000 0%,rgba(0,0,0,.35) 55%,transparent 80%)}
  .pad.on{display:flex}
  .pad-top{position:relative;z-index:2;display:flex;align-items:center;gap:10px;flex:0 0 auto;
    min-height:48px;flex-wrap:wrap;padding-bottom:10px;
    border-bottom:1px solid rgba(150,180,215,.12)}
  .pad-hud{display:flex;gap:7px;flex:1 1 auto;min-width:0;flex-wrap:wrap}
  .pchip{flex:0 0 auto;display:inline-flex;align-items:center;gap:6px;padding:6px 12px;
    border-radius:7px;background:rgba(17,24,32,.9);border:1px solid rgba(150,180,215,.14);
    font-size:12px;letter-spacing:.4px;color:var(--dim);white-space:nowrap;
    box-shadow:inset 0 1px 0 rgba(255,255,255,.04)}
  .pchip b{color:var(--txt);font-weight:700;font-family:var(--mono);font-variant-numeric:tabular-nums}
  .pchip.ok{border-color:rgba(52,211,153,.45);color:var(--ok)}
  .pchip.warn{border-color:rgba(224,168,78,.45);color:var(--warn)}
  .pchip.bad{border-color:rgba(248,113,113,.45);color:var(--bad)}
  .pad-btns{margin-left:auto;display:flex;gap:7px;flex:0 0 auto;flex-wrap:wrap;justify-content:flex-end}
  .pbtn{flex:0 0 auto;min-width:62px;padding:10px 15px;white-space:nowrap;border-radius:8px;
    border:1px solid rgba(150,180,215,.16);background:linear-gradient(180deg,#182430,#111a23);
    color:var(--txt);font-size:13px;font-weight:600;letter-spacing:.5px;cursor:pointer;
    -webkit-tap-highlight-color:transparent;box-shadow:inset 0 1px 0 rgba(255,255,255,.05)}
  .pbtn:active{transform:translateY(1px)}
  .pbtn.on{background:linear-gradient(180deg,#3a2c14,#2a2010);border-color:var(--accent);color:var(--accent);
    box-shadow:inset 0 0 0 1px rgba(224,168,78,.28)}
  .pbtn.arm.on{background:linear-gradient(180deg,#3a2c14,#2a2010);color:var(--accent)}
  .pbtn.danger{background:linear-gradient(180deg,#3a171d,#241318);border-color:rgba(248,113,113,.6);color:#ffd9d9}
  .pbtn.ghost{color:var(--dim);background:linear-gradient(180deg,#141c24,#0d141c)}
  .pbtn.arm{border-color:rgba(52,211,153,.5);color:#a7f3d0;background:linear-gradient(180deg,#12291f,#0f2019)}
  .pad-body{position:relative;z-index:1;flex:1 1 auto;display:grid;min-height:0;
    grid-template-columns:minmax(0,1fr) minmax(0,1.05fr) minmax(0,1fr);
    align-items:end;gap:12px;padding:12px 4px 2px}
  .stick-wrap{display:flex;flex-direction:column;align-items:center;gap:9px;
    padding:14px 16px 12px;border-radius:18px;
    background:radial-gradient(circle at 50% 72%,rgba(30,44,58,.52),rgba(14,20,27,.18) 72%);
    border:1px solid rgba(150,180,215,.08)}
  .stick{position:relative;width:min(46vmin,238px);height:min(46vmin,238px);
    min-width:136px;min-height:136px;border-radius:50%;
    background:radial-gradient(circle at 50% 38%,#1b2a3b,#0a1016 70%);
    border:1px solid rgba(150,180,215,.18);
    box-shadow:inset 0 0 34px rgba(0,0,0,.72),0 10px 26px rgba(0,0,0,.5),
               0 0 0 6px rgba(150,180,215,.03);
    touch-action:none}
  .stick::before{content:"";position:absolute;inset:0;border-radius:50%;pointer-events:none;
    background:repeating-conic-gradient(from 0deg,rgba(160,190,220,.20) 0deg 1.1deg,transparent 1.1deg 15deg);
    -webkit-mask-image:radial-gradient(circle,transparent 0 88%,#000 89%);
    mask-image:radial-gradient(circle,transparent 0 88%,#000 89%)}
  .stick .ring{position:absolute;inset:16%;border-radius:50%;border:1px dashed rgba(150,180,215,.22)}
  .stick .axis{position:absolute;background:rgba(150,180,215,.18)}
  .stick .knob{position:absolute;left:50%;top:50%;width:36%;height:36%;border-radius:50%;
    transform:translate(-50%,-50%);
    background:radial-gradient(circle at 38% 30%,#42596f,#1b2836 62%,#131c26);
    border:1px solid rgba(150,180,215,.35);
    box-shadow:0 6px 16px rgba(0,0,0,.55),inset 0 2px 6px rgba(255,255,255,.10);will-change:transform}
  .stick .knob::after{content:"";position:absolute;inset:32%;border-radius:50%;
    border:1px solid rgba(255,255,255,.10);background:rgba(255,255,255,.03)}
  .stick.act{border-color:rgba(224,168,78,.55);
    box-shadow:inset 0 0 34px rgba(0,0,0,.7),0 0 0 6px rgba(224,168,78,.07),0 10px 26px rgba(0,0,0,.5)}
  .stick.act .knob{border-color:var(--accent);
    box-shadow:0 0 22px rgba(224,168,78,.45),inset 0 2px 6px rgba(255,255,255,.12)}
  .stick-cap{font-size:11.5px;color:var(--dim);letter-spacing:.6px}
  .pad-center{position:relative;display:flex;flex-direction:column;align-items:center;justify-content:center;
    gap:14px;height:100%;min-height:0;padding:8px 0}
  #phz{width:min(34vmin,228px);height:min(34vmin,228px);display:block;border-radius:50%;
    box-shadow:0 0 0 1px rgba(150,180,215,.22),0 0 0 9px rgba(150,180,215,.035),
      0 0 46px rgba(0,0,0,.6),0 0 64px rgba(224,168,78,.05)}
  .pvals{display:flex;gap:10px}
  .pv{text-align:center;min-width:92px;padding:8px 12px;border-radius:9px;
    background:rgba(17,24,32,.82);border:1px solid rgba(150,180,215,.12);
    box-shadow:inset 0 1px 0 rgba(255,255,255,.04)}
  .pv span{display:block;font-size:10.5px;color:var(--dim);letter-spacing:.8px;margin-bottom:2px}
  .pv b{font-size:21px;font-family:var(--mono);font-variant-numeric:tabular-nums}
  .pv small{font-size:10.5px;color:var(--dim);margin-left:2px}
  .pmot{display:flex;gap:6px;align-items:flex-end;height:38px;padding:6px 10px;
    border-radius:9px;background:rgba(17,24,32,.72);border:1px solid rgba(150,180,215,.1)}
  .pmot i{position:relative;width:12px;height:100%;overflow:hidden;border-radius:3px;
    background:#0c131a;border:1px solid rgba(150,180,215,.14)}
  .pmot i::after{content:"";position:absolute;left:0;right:0;bottom:0;height:var(--h,0%);
    background:linear-gradient(180deg,var(--accent),#8a6425)}
  .padtools{position:absolute;left:50%;transform:translateX(-50%);
    bottom:max(10px,env(safe-area-inset-bottom));display:flex;gap:9px;z-index:5}
  .padtools button{width:auto;min-width:56px;height:34px;padding:0 15px;font-size:12px;
    letter-spacing:.6px;border-radius:999px;background:rgba(17,24,32,.86);
    border:1px solid rgba(150,180,215,.16);color:var(--dim);backdrop-filter:blur(8px)}
  .padtools button:active{color:var(--accent);border-color:var(--accent)}
  @media (orientation:portrait){
    /* 竖屏下摇杆并排放满底部，浮动工具条会压到摇杆，改为文档流中部一行 */
    .padtools{position:static;left:auto;transform:none;justify-content:center;margin:4px 0 2px}
    .pad-top{flex-direction:column;align-items:stretch;gap:8px;padding-bottom:8px}
    .pad-hud{width:100%;justify-content:center}
    .pad-btns{width:100%;margin-left:0;justify-content:center}
    .pad-center{padding-top:4px;gap:10px}
    .stick{width:min(42vw,196px);height:min(42vw,196px)}
    .stick-wrap{padding:10px 12px 8px;border-radius:14px}
    #phz{width:min(44vw,186px);height:min(44vw,186px)}
    .pv{min-width:76px;padding:6px 9px}
    .pv b{font-size:18px}
    .pbtn{padding:9px 11px;font-size:12.5px;min-width:0}
  }
  @media (prefers-reduced-motion: reduce){
    *,*::before,*::after{animation-duration:.01ms!important;transition-duration:.01ms!important}
  }

  /* ===== 手柄控制舱（独立页面）===== */
  #gpPage{position:fixed;inset:0;z-index:60;display:none;flex-direction:column;
    background:radial-gradient(1100px 620px at 28% -12%,#151c23 0%,#0b0e11 62%);
    padding:20px 26px 28px;overflow:auto}
  #gpPage.show{display:flex}
  .gp-head{display:flex;align-items:center;gap:14px;margin-bottom:16px;flex-wrap:wrap}
  .gp-back{display:inline-flex;align-items:center;gap:8px;background:#171d23;border:1px solid #2a333d;
    color:var(--txt);border-radius:10px;padding:9px 15px;font-size:13.5px;cursor:pointer;transition:.15s;font-family:inherit}
  .gp-back:hover{border-color:var(--accent);color:var(--accent-2)}
  .gp-title{font-size:19px;font-weight:700;letter-spacing:.4px;line-height:1.2}
  .gp-title small{display:block;color:var(--dim);font-size:12px;font-weight:500;letter-spacing:.2px;margin-top:2px}
  .gp-head .spacer{flex:1}
  .gp-status{display:inline-flex;align-items:center;gap:8px;padding:7px 14px;border-radius:999px;
    background:#141a20;border:1px solid #28313a;font-size:12.5px;color:var(--dim);white-space:nowrap}

  .gp-main{flex:1;display:grid;grid-template-columns:minmax(0,1.5fr) minmax(300px,1fr);
    gap:26px;align-items:center;max-width:1480px;width:100%;margin:0 auto}
  @media (max-width:900px){.gp-main{grid-template-columns:1fr;gap:18px;align-items:start}}

  .gp-hero{position:relative;display:grid;place-items:center;padding:8px 0}
  .gp-hero::before{content:'';position:absolute;width:72%;height:64%;border-radius:50%;
    background:radial-gradient(closest-side,rgba(224,168,78,.10),transparent 72%);filter:blur(4px);pointer-events:none}

  /* 三栏：手柄+电机 / 状态+姿态 / 摇杆+按键 */
  .gp-flex{flex:1 1 auto;display:flex;align-items:center;justify-content:center;min-height:0}
  .gp-main{flex:0 0 auto;display:grid;grid-template-columns:minmax(0,1.32fr) minmax(270px,.86fr) minmax(250px,.82fr);
    gap:16px;align-items:stretch;max-width:1560px;width:100%;margin:0 auto}
  @media (max-width:1180px){.gp-main{grid-template-columns:minmax(0,1fr) minmax(0,1fr)}
    .gp-col:first-child{grid-column:1/-1}}
  @media (max-width:820px){.gp-main{grid-template-columns:1fr}.gp-col:first-child{grid-column:auto}}

  /* ===== 手机横屏（矮屏）：紧凑三栏，尽量一屏放下，手柄图必须可见 ===== */

  /* 极矮（如 375 高）再收一档：隐藏原始数据、姿态球更小 */


  /* 横屏一屏放下：四格改一行、按键两列、原始数据只留校准 */

  .gp-col{display:flex;flex-direction:column;gap:14px;min-width:0}
  .gp-col > .gp-card{flex:0 0 auto}
  .gp-col:first-child > .gp-hero{flex:1 1 auto;display:grid;place-items:center;min-height:0}
  .gp-col{align-items:stretch}

  .gp-stats4{display:grid;grid-template-columns:1fr 1fr;gap:9px}
  .gp-stat4{background:#0c1014;border:1px solid #232b34;border-radius:9px;padding:8px 11px}
  .gp-stat4 span{display:block;font-size:11px;color:var(--dim);letter-spacing:.2px}
  .gp-stat4 b{font:700 18px var(--mono);color:var(--accent-2)}
  .gp-stat4 i{font-size:11px;color:var(--dim);font-style:normal;margin-left:2px}

  /* 姿态球 */
  .gp-attwrap{position:relative;height:232px;margin-top:2px}
  #gpAtt{width:100%;height:100%;display:block}
  .gp-atttxt{margin-top:6px;font:12px var(--mono);color:var(--dim);text-align:center}

  /* 电机输出 */
  .gp-motors{display:grid;grid-template-columns:1fr 1fr;gap:9px 18px}
  .gp-motor .mini{display:flex;justify-content:space-between;font-size:11.5px;color:var(--dim);margin-bottom:4px}

  /* 右侧信息栏 */
  .gp-panel{display:flex;flex-direction:column;gap:14px;min-width:0}
  .gp-card{background:linear-gradient(180deg,#131920,#0f141a);border:1px solid #28313a;
    border-radius:14px;padding:15px 17px}
  .gp-card h3{margin:0 0 11px;font-size:11.5px;letter-spacing:1.2px;color:var(--dim);font-weight:600}
  .gp-axes{display:grid;grid-template-columns:1fr 1fr;gap:10px}
  .gp-axis{background:#0c1014;border:1px solid #232b34;border-radius:10px;padding:9px 11px}
  .gp-axis .lab{font-size:11px;color:var(--dim);letter-spacing:.4px}
  .gp-axis .v{font:700 19px var(--mono);color:var(--accent-2);margin-top:1px}
  .gp-axis .bar{height:4px;background:#1b222a;border-radius:3px;margin-top:7px;position:relative;overflow:hidden}
  .gp-axis .bar i{position:absolute;top:0;height:100%;width:0;background:var(--accent);border-radius:3px;transition:width .06s,left .06s}
  .gp-keylist{display:grid;gap:7px}
  .gp-key{display:flex;align-items:center;gap:10px;font-size:12.5px;color:var(--txt);
    background:#0d1217;border:1px solid #222a33;border-radius:9px;padding:7px 11px}
  .gp-key .b{display:grid;place-items:center;min-width:24px;height:24px;border-radius:6px;
    background:#232a32;border:1px solid #3c454f;font:700 11px var(--mono);color:#cfd6df;transition:.1s}
  .gp-key .b.on{background:var(--accent);border-color:var(--accent-2);color:#1a1408;
    box-shadow:0 0 10px rgba(224,168,78,.7)}
  .gp-key small{margin-left:auto;color:var(--dim);font-size:11.5px}
  .gp-raw{font:11px/1.7 var(--mono);color:var(--dim);background:#0a0d10;border:1px solid #202832;
    border-radius:10px;padding:10px 12px;white-space:pre-wrap;word-break:break-all;min-height:66px}
  .gp-cal{display:flex;gap:8px;flex-wrap:wrap}
  .gp-cal button{font-size:12.5px;padding:8px 13px}

  @media (max-height:560px) and (orientation:landscape){
    #gpPage{padding:6px 10px 8px;justify-content:flex-start}
    .gp-head{margin-bottom:6px;gap:8px}
    .gp-title{font-size:13px;line-height:1.15}
    .gp-title small{display:none}
    .gp-back{padding:5px 10px;font-size:11.5px;border-radius:8px}
    .gp-status{padding:4px 10px;font-size:11px}
    .gp-flex{align-items:flex-start;overflow-y:auto}
    /* 恢复三栏（覆盖 1180/820 断点的两栏/单栏） */
    .gp-main{grid-template-columns:minmax(0,1.15fr) minmax(0,.95fr) minmax(0,.88fr);
      gap:8px;align-items:start;max-width:none}
    .gp-col:first-child{grid-column:auto}
    .gp-col{gap:8px}
    /* 手柄图：限高，保证一定露出来 */
    .gp-col:first-child > .gp-hero{flex:0 0 auto;display:block}
    .gp-stage{max-width:none;width:100%;aspect-ratio:1000/520;max-height:150px}
    .gp-card{padding:7px 9px;border-radius:10px}
    .gp-card h3{font-size:9.5px;letter-spacing:.8px;margin-bottom:5px}
    /* 状态区压缩 */
    .gp-armrow{margin-bottom:5px;gap:6px}
    .gp-arm{font-size:10.5px;padding:2.5px 8px}
    .gp-mode{font-size:10px}
    .gp-state{font-size:9.5px;margin-bottom:6px}
    .gp-stats4{gap:5px}
    .gp-stat4{padding:4px 7px;border-radius:7px}
    .gp-stat4 span{font-size:9px}
    .gp-stat4 b{font-size:14px}
    .gp-attwrap{height:96px}
    .gp-atttxt{font-size:9.5px;margin-top:3px}
    /* 摇杆/按键压缩 */
    .gp-axes{gap:5px}
    .gp-axis{padding:4px 7px;border-radius:7px}
    .gp-axis .lab{font-size:8.5px}
    .gp-axis .v{font-size:12.5px;margin-top:0}
    .gp-axis .bar{margin-top:4px;height:3px}
    .gp-keylist{gap:4px}
    .gp-key{padding:4px 7px;font-size:10.5px;border-radius:7px;gap:7px}
    .gp-key .b{min-width:18px;height:18px;border-radius:4px;font-size:9px}
    .gp-key small{font-size:9px}
    .gp-raw{min-height:0;max-height:58px;overflow:auto;font-size:9px;line-height:1.45;padding:5px 7px;border-radius:7px}
    .gp-cal{gap:5px}
    .gp-cal button{font-size:10px;padding:4px 8px;border-radius:6px}
    .gp-motors{gap:4px 14px}
    .gp-motor .mini{font-size:9.5px;margin-bottom:3px}
    .gp-motor .bar{height:4px}
  }
  @media (max-height:400px) and (orientation:landscape){
    .gp-stage{max-height:112px}
    .gp-attwrap{height:78px}
    .gp-card:nth-child(3) .gp-raw{max-height:40px}
    .gp-stat4 b{font-size:12.5px}
    .gp-key small{display:none}
  }
  @media (max-height:560px) and (orientation:landscape){
    .gp-stats4{grid-template-columns:repeat(4,1fr);gap:4px}
    .gp-stat4{padding:4px 6px}
    .gp-stat4 span{font-size:8.5px;letter-spacing:0;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
    .gp-stat4 b{font-size:12.5px}
    .gp-stat4 i{font-size:8.5px}
    .gp-attwrap{height:74px}
    .gp-keylist{grid-template-columns:1fr 1fr;gap:4px}
    .gp-key{padding:4px 6px;font-size:10px;gap:5px}
    .gp-key small{display:none}
    .gp-card-raw h3{display:none}
    .gp-card-raw .gp-raw{display:none}
    .gp-card-raw{padding:6px 8px}
    .gp-cal{margin-top:0 !important}
    /* 4 轴排一行，避免窄屏换行把右列撑高 */
    .gp-axes{grid-template-columns:repeat(4,1fr);gap:4px}
    .gp-axis .lab{font-size:8px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
    .gp-axis .v{font-size:11.5px}
    /* 姿态球利用中间列高度 */
    .gp-attwrap{height:92px}
  }

  /* 解锁状态 + 四格数据 */
  .gp-armrow{display:flex;align-items:center;gap:10px;margin-bottom:8px}
  .gp-arm{font-size:13px;font-weight:700;letter-spacing:.5px;padding:5px 13px;border-radius:999px;
    background:#2a1618;border:1px solid #5a272c;color:#e8a5a5;transition:.15s}
  .gp-arm.on{background:#12281d;border-color:#2f6b4a;color:#8fe0b4;box-shadow:0 0 12px rgba(111,191,143,.25)}
  .gp-mode{margin-left:auto;font-size:12px;color:var(--dim);font-family:var(--mono);text-align:right}
  .gp-state{font-size:11.5px;color:var(--dim);margin-bottom:11px;line-height:1.5;
    white-space:nowrap;overflow:hidden;text-overflow:ellipsis}

  .gp-svg{width:100%;max-width:760px;height:auto;position:relative;filter:drop-shadow(0 26px 48px rgba(0,0,0,.62))}

  /* 手柄：线稿底图 + 对齐热区覆盖层 */
  .gp-stage{position:relative;width:100%;max-width:820px;margin:0 auto;aspect-ratio:1000/520}
  .gp-img{position:absolute;inset:0;width:100%;height:100%;object-fit:contain;
    filter:drop-shadow(0 24px 46px rgba(0,0,0,.6));pointer-events:none}
  .gp-overlay{position:absolute;inset:0;width:100%;height:100%}
  /* 摇杆环与可动圆点 */
  .gp-ring{fill:none;stroke:rgba(224,168,78,.22);stroke-width:1.5}
  .gp-knob{fill:rgba(224,168,78,.16);stroke:rgba(240,192,106,.55);stroke-width:1.5}
  /* 普通热区（十字键/徽标/View/Menu）：按下琥珀发光 */
  .gp-hot{fill:transparent;stroke:transparent;stroke-width:2;
    transition:fill .08s,stroke .08s,filter .08s}
  .gp-hot.on{fill:rgba(224,168,78,.28);stroke:rgba(240,192,106,.95);
    filter:drop-shadow(0 0 10px rgba(224,168,78,.85))}
  /* ABXY：按下显示各自颜色光（绿A/红B/蓝X/黄Y），贴合 Xbox 辨识 */
  .gp-hot-a.on{fill:rgba(120,220,90,.30);stroke:rgba(160,240,130,.95);filter:drop-shadow(0 0 11px rgba(120,220,90,.95))}
  .gp-hot-b.on{fill:rgba(255,90,90,.30);stroke:rgba(255,140,140,.95);filter:drop-shadow(0 0 11px rgba(255,90,90,.95))}
  .gp-hot-x.on{fill:rgba(90,160,255,.30);stroke:rgba(140,200,255,.95);filter:drop-shadow(0 0 11px rgba(90,160,255,.95))}
  .gp-hot-y.on{fill:rgba(255,205,70,.30);stroke:rgba(255,225,130,.95);filter:drop-shadow(0 0 11px rgba(255,205,70,.95))}


  @media (max-width:560px){
    #gpPage{padding:14px 14px 22px}
    .gp-title{font-size:16px}
    .gp-axis .v{font-size:17px}
  }
</style>
</head>
<body>
<div class="app">
  <header>
    <div class="brand"><div class="logo">✦</div><div>悬停控制台<div class="sub">YaoKun Drone · Hover V2</div></div></div>
    <div class="spacer"></div>
    <button id="padOpen" class="pill" title="手机横屏虚拟摇杆"
            style="cursor:pointer;border-color:rgba(56,189,248,.55);color:var(--accent)">遥控台</button>
    <button id="gpOpen" class="pill" title="连接游戏手柄进行操控"
            style="cursor:pointer;border-color:rgba(224,168,78,.55);color:var(--accent)">手柄</button>
    <span class="pill"><i class="dot" id="linkDot"></i><span id="linkTxt">未连接</span></span>
    <span class="pill">数据间隔 <b class="val" id="latency">--</b> ms</span>
    <span class="pill" id="battPill">电池 <b class="val" id="batt">--</b> V</span>
    <span class="pill" title="固件编译时间，用来确认有没有烧对版本">固件 <b id="fwVer">--</b></span>
  </header>

  <div class="grid">
    <!-- 左：姿态 + 关键数值 -->
    <section class="card">
      <h2>姿态 · 动力输出</h2>
      <div class="att-wrap">
        <canvas id="att"></canvas>
        <div class="att-hud">
          <span class="chip">姿态 <b id="attTxt">0.0 / 0.0 / 0</b></span>
          <span class="chip">环频 <b id="loopHz">--</b> Hz</span>
        </div>
      </div>
      <div class="divider"></div>

      <div class="row between">
        <div style="flex:1;min-width:180px">
          <div class="row between"><span class="mini">油门输出</span><span class="mini val" id="thrTxt">0%</span></div>
          <div class="bar" id="thrBarWrap"><i id="thrBar"></i></div>
        </div>
        <div style="flex:1;min-width:180px">
          <div class="row between"><span class="mini">悬停基准</span><span class="mini val" id="hoverTxt">--</span></div>
          <div class="bar"><i id="hoverBar"></i></div>
        </div>
      </div>

      <div class="row" style="margin-top:12px;gap:14px">
        <span class="pill"><i class="dot" id="tofDot"></i>TOF <b id="tofTxt">--</b></span>
        <span class="pill"><i class="dot" id="altDot"></i>估计器 <b id="altStateTxt">--</b></span>
        <span class="pill"><i class="dot" id="flowDot"></i>光流 <b id="flowTxt">--</b></span>
        <span class="pill"><i class="dot" id="baroDot"></i>气压 <b id="baroTxt">--</b></span>
        <span class="pill" id="posPill" style="display:none"><i class="dot" id="posDot"></i>定点 <b id="posTxt">--</b></span>
      </div>

      <div class="divider"></div>
      <h2>电机输出</h2>
      <div class="motors">
        <div class="motor">
          <div class="mini"><span>M0 左前</span><span class="val" id="m0t">0%</span></div>
          <div class="bar"><i id="m0b"></i></div>
        </div>
        <div class="motor">
          <div class="mini"><span>M1 右前</span><span class="val" id="m1t">0%</span></div>
          <div class="bar"><i id="m1b"></i></div>
        </div>
        <div class="motor">
          <div class="mini"><span>M2 右后</span><span class="val" id="m2t">0%</span></div>
          <div class="bar"><i id="m2b"></i></div>
        </div>
        <div class="motor">
          <div class="mini"><span>M3 左后</span><span class="val" id="m3t">0%</span></div>
          <div class="bar"><i id="m3b"></i></div>
        </div>
      </div>
    </section>

    <!-- 右：高度 + 飞行操作（两张独立卡片，避免大块留白） -->
    <div class="side-stack">

      <section class="card">
        <h2>高度带 · 飞行数据</h2>
        <div class="alt-flex">
          <div class="alt-row">
            <div class="tape" id="tape">
              <div class="fill" id="tapeFill"></div>
              <div class="target" id="tapeTarget"></div>
              <div class="now" id="tapeNow">0.00</div>
            </div>
            <div class="tape-legend">
              <div>1.00 m</div><div>0.75 m</div><div>0.50 m</div><div>0.25 m</div><div>0 m</div>
            </div>
          </div>
          <div class="stats stats-2">
            <div class="stat"><div class="k">离地高度</div><div class="v"><span id="alt">0.00</span><small>m</small></div></div>
            <div class="stat"><div class="k">垂直速度</div><div class="v"><span id="vz">0.00</span><small>m/s</small></div></div>
            <div class="stat"><div class="k">目标高度</div><div class="v"><span id="altSp">--</span><small>m</small></div></div>
            <div class="stat"><div class="k">续航</div><div class="v"><span id="vbatt2">--</span><small>V</small></div></div>
          </div>
        </div>
        <div class="mini" style="margin-top:10px">虚线为目标高度 · 琥珀为当前高度</div>
      </section>

      <section class="card">
        <h2>飞行操作</h2>
        <div class="modes">
          <button id="modeManual">手动</button>
          <button id="modeAlt">定高悬停</button>
          <button id="modeTakeoff">一键起飞</button>
        </div>

        <div class="row between" style="margin-top:12px">
          <span class="mini">定点保持（离地 &gt;9cm 自动接管）</span>
          <button id="posBtn" style="padding:4px 12px;font-size:12px">开</button>
        </div>
        <div class="row" style="margin-top:12px">
          <button class="primary" id="armBtn" style="flex:1;padding:15px 12px;font-size:15px">长按解锁</button>
          <button class="danger" id="killBtn" style="flex:1;padding:15px 12px;font-size:15px">紧急停止</button>
        </div>
        <div class="row" style="margin-top:10px">
          <button id="clearKillBtn" style="flex:1;padding:11px 12px;font-size:13px">解除急停锁</button>
        </div>
        <div class="mini" style="margin-top:10px" id="stateTxt">状态：未连接</div>
      </section>

    </div>
  </div>

  <!-- 键盘 · 调试命令 -->
  <section class="card" style="margin-top:14px">
      <h2 style="margin:0">键盘操作</h2>

      <div style="margin-top:16px">
        <div class="kbd-row">
          <div class="kbd-pair">
            <div class="kbd-block">
              <div class="kbd-cap">油门 / 横滚</div>
              <div class="keypad">
                <div></div><div class="key" data-k="KeyW">W<small>油门+</small></div><div></div>
                <div class="key" data-k="KeyA">A<small>左偏</small></div>
                <div class="key" data-k="KeyS">S<small>油门-</small></div>
                <div class="key" data-k="KeyD">D<small>右偏</small></div>
                <div class="key wide" data-k="Space">空格 · 紧急停止</div>
              </div>
            </div>
            <div class="kbd-block">
              <div class="kbd-cap">平移 / 定高</div>
              <div class="keypad">
                <div></div><div class="key" data-k="ArrowUp">↑<small>前进</small></div><div></div>
                <div class="key" data-k="ArrowLeft">←<small>左移</small></div>
                <div class="key" data-k="ArrowDown">↓<small>后退</small></div>
                <div class="key" data-k="ArrowRight">→<small>右移</small></div>
                <div class="key wide" data-k="KeyF">F · 定高开关</div>
              </div>
            </div>
          </div>

          <div class="kbd-block kbd-legend">
            <div class="kbd-cap">快捷键</div>
            <div class="legend">
              <div><kbd>T</kbd>一键起飞</div>
              <div><kbd>H</kbd>定点开/关</div>
              <div><kbd>R</kbd>油门归零</div>
              <div><kbd>Shift</kbd>精细模式</div>
              <div><kbd>Esc</kbd>上锁</div>
              <div><kbd>?</kbd>显示帮助</div>
            </div>
          </div>
        </div>
      </div>

      <div class="divider"></div>
      <h2>调试命令</h2>
      <div class="row">
        <input id="cmdInput" aria-label="调试命令输入" autocomplete="off" spellcheck="false"
               placeholder="如 HVGOFF,SET,10 / I2CSCAN / YHOLD,0 / POSHOLD,0"
               style="flex:1;min-width:0;background:#0c0e10;border:1px solid #2e343b;border-radius:6px;
                      padding:9px 11px;color:var(--txt);font:13px var(--mono);outline:none">
        <button id="cmdSend">发送</button>
      </div>
      <div class="mini" style="margin-top:6px">常用：HVGOFF,SET,&lt;mm&gt; · I2CSCAN（扫总线）· YHOLD,0 · POSHOLD,0 · FLOWAXIS,0,0,0,1</div>
    </section>

  <!-- 校准 · 电机测试 · 外设 -->
  <section class="card" style="margin-top:14px">
    <h2>校准 · 测试 · 外设</h2>
    <div class="tools-grid">

      <div class="tool">
        <h3>姿态校准</h3>
        <div class="seg">
          <button id="calLevel">水平校准</button>
          <button id="calGyro">陀螺仪校准</button>
        </div>
        <div class="lbl" style="margin-top:9px">
          <span style="width:34px">状态</span>
          <span class="badge" id="calBadge">--</span>
        </div>
        <div class="cal-read">
          <div><span class="k">横滚</span><b id="calRoll">0.0</b><small>°</small></div>
          <div><span class="k">俯仰</span><b id="calPitch">0.0</b><small>°</small></div>
          <div><span class="k">偏航</span><b id="calYaw">0</b><small>°</small></div>
        </div>
        <div class="mini" style="margin-top:6px">
          水平校准：飞机放平点一次，把当前姿态记为零点（存 NVS）。<br>
          陀螺仪校准：必须上锁，点后保持静止约 2 秒（会短鸣两声）。
        </div>

        <div class="divider" style="margin:10px 0"></div>
        <div class="lbl">
          <span style="width:74px">TOF 零点</span>
          <input id="goffIn" class="inp" value="10"> mm
          <button id="goffSet">应用</button>
          <span class="badge" id="goffBadge">--</span>
        </div>
        <div class="mini" style="margin-top:6px">
          用尺量 <b>TOF 镜头 → 地面</b> 后填入。离地高度 = TOF 读数 − 零点；
          填错会让高度整体偏一个固定量（本机约 10mm）。
        </div>
      </div>

      <div class="tool">
        <h3>电机测试 <span class="badge bad">先拆桨</span></h3>
        <div class="lbl">
          油门 <input id="mtThr" class="inp" value="0.12">
          时间 <input id="mtMs" class="inp" value="600"> ms
        </div>
        <div class="seg" style="margin-top:8px">
          <button data-mt="0">M0 左前</button>
          <button data-mt="1">M1 右前</button>
          <button data-mt="2">M2 右后</button>
          <button data-mt="3">M3 左后</button>
        </div>
        <div class="row" style="margin-top:8px">
          <button class="danger" id="mtStop" style="flex:1">全部停止</button>
        </div>
        <div class="mini" style="margin-top:6px">
          仅上锁状态可用，且油门必须归零（按 <kbd>R</kbd>）。上限：油门 0.20、时长 2000ms。<br>
          X 型布局，机头在 M0 与 M1 之间。
        </div>
      </div>

      <div class="tool">
        <h3>电机配平 <span class="badge">MGAIN</span></h3>
        <div class="lbl">
          <span style="width:56px">M1 右前</span>
          <input id="mg1" class="rng" type="range" min="0.75" max="1.60" step="0.01" value="1">
          <b class="num" id="mg1t">1.00</b>
        </div>
        <div class="lbl" style="margin-top:6px">
          <span style="width:56px">M2 右后</span>
          <input id="mg2" class="rng" type="range" min="0.75" max="1.60" step="0.01" value="1">
          <b class="num" id="mg2t">1.00</b>
        </div>
        <div class="lbl" style="margin-top:6px">
          <span style="width:56px">M3 左后</span>
          <input id="mg3" class="rng" type="range" min="0.75" max="1.60" step="0.01" value="1">
          <b class="num" id="mg3t">1.00</b>
        </div>
        <div class="lbl" style="margin-top:6px">
          <span style="width:56px">M4 左前</span>
          <input id="mg4" class="rng" type="range" min="0.75" max="1.60" step="0.01" value="1">
          <b class="num" id="mg4t">1.00</b>
        </div>
        <div class="row" style="margin-top:8px">
          <button id="mgReset" style="flex:1">全部复位 1.00</button>
        </div>
        <div class="mini" style="margin-top:6px">
          单测 0.18 油门，拖到位置松手即生效并存 NVS。数值越大该路推力越强；范围 0.75~1.60。
        </div>
      </div>

      <div class="tool">
        <h3>光流诊断</h3>
        <div class="lbl">
          <span style="width:74px">质量 q</span><b class="num" id="fq">--</b>
          <span style="margin-left:10px">位移</span>
          <b class="num" id="fdx">--</b>/<b class="num" id="fdy">--</b> px
        </div>
        <div class="lbl" style="margin-top:8px">
          <span style="width:74px">速度估计</span>
          <b class="num" id="fpv">--</b> m/s
          <span class="badge" id="fpvn">--</span>
        </div>
        <div class="lbl" style="margin-top:6px">
          <span style="width:74px">离地高度</span>
          <b class="num" id="fz">--</b> m
          <span class="badge" id="fzok">--</span>
        </div>
        <div class="mini" style="margin-top:6px">
          有 q 但位移一直是 0 → 光流没出运动帧（地面太素/太暗/镜头太近）。<br>
          位移在变但速度为 0 → 离地高度需 &gt;30mm，否则换算不出来。
        </div>
      </div>

      <div class="tool">
        <h3>蜂鸣器</h3>
        <div class="row between">
          <label class="sw"><input type="checkbox" id="buzOn"> 启用蜂鸣器</label>
          <span class="badge" id="buzBadge">--</span>
        </div>
        <div class="lbl" style="margin-top:10px">
          <span style="width:74px">音量</span>
          <input type="range" id="buzVol" class="rng" min="0" max="100" value="60">
          <b class="num" id="buzVolTxt">60</b>
        </div>
        <div class="lbl" style="margin-top:6px">
          <span style="width:74px">起飞音效</span>
          <input type="range" id="buzRep" class="rng" min="1" max="10" value="3">
          <b class="num" id="buzRepTxt">3</b> 次
        </div>
        <div class="mini" style="margin-top:6px">
          松手即下发并写 NVS。取消“启用”= 静音，不影响故障告警逻辑与飞行。
        </div>
      </div>

      <div class="tool">
        <h3>灯光与滤波器</h3>
        <div class="row between">
          <button id="ledBtn">关闭全部灯光</button>
          <span class="badge" id="ledBadge">--</span>
        </div>
        <div class="lbl" style="margin-top:10px">
          <span style="width:74px">姿态滤波</span>
          <select id="imuSel" class="inp" style="width:auto;text-align:left">
            <option value="0">Madgwick</option>
            <option value="1">Mahony（默认）</option>
            <option value="2">互补滤波</option>
          </select>
        </div>
        <div class="mini" style="margin-top:6px">
          关灯不影响 WiFi、传感器、蜂鸣器与失控保护。滤波器仅上锁时可切换。
        </div>
      </div>

    </div>
  </section>
</div>

<!-- ================= 手机横屏遥控台 ================= -->
<div class="pad" id="pad">
  <div class="pad-top">
    <div class="pad-hud">
      <span class="pchip" id="pMode">手动</span>
      <span class="pchip" id="pAltChip"><b id="pAlt">0.00</b> m</span>
      <span class="pchip" id="pPosChip">定点 --</span>
      <span class="pchip" id="pBattChip"><b id="pBatt">--</b> V</span>
      <span class="pchip" id="pLinkChip">未连接</span>
    </div>
    <div class="pad-btns">
      <button class="pbtn arm" id="pArm">长按解锁</button>
      <button class="pbtn" id="pAltBtn">定高</button>
      <button class="pbtn" id="pPosBtn">定点</button>
      <button class="pbtn" id="pTko">起飞</button>
      <button class="pbtn danger" id="pKill">急停</button>
      <button class="pbtn ghost" id="pUnkill" title="解除急停锁（急停后需解锁再飞时用）">解急停</button>
      <button class="pbtn ghost" id="pBack" title="打开完整设置页">设置</button>
    </div>
  </div>

  <div class="pad-body">
    <div class="stick-wrap">
      <div class="stick" id="stickL">
        <div class="axis" style="left:50%;top:8%;bottom:8%;width:1px;transform:translateX(-50%)"></div>
        <div class="axis" style="top:50%;left:8%;right:8%;height:1px;transform:translateY(-50%)"></div>
        <div class="ring"></div>
        <div class="knob"></div>
      </div>
      <div class="stick-cap">左：油门（推上加速）· 偏航</div>
    </div>

    <div class="pad-center">
      <canvas id="phz"></canvas>
      <div class="pvals">
        <div class="pv"><span>高度</span><b id="pAlt2">0.00</b><small>m</small></div>
        <div class="pv"><span>垂速</span><b id="pVz">0.00</b><small>m/s</small></div>
        <div class="pv"><span>油门</span><b id="pThr">0</b><small>%</small></div>
      </div>
      <div class="pmot" id="pMot"><i></i><i></i><i></i><i></i></div>
    </div>

    <div class="stick-wrap">
      <div class="stick" id="stickR">
        <div class="axis" style="left:50%;top:8%;bottom:8%;width:1px;transform:translateX(-50%)"></div>
        <div class="axis" style="top:50%;left:8%;right:8%;height:1px;transform:translateY(-50%)"></div>
        <div class="ring"></div>
        <div class="knob"></div>
      </div>
      <div class="stick-cap">右：俯仰（推上前进）· 横滚</div>
    </div>
  </div>

  <div class="padtools">
    <button id="pFull" title="进入全屏并锁定横屏">全屏</button>
    <button id="pExit" title="退出全屏">退出</button>
  </div>
</div>

<!-- ===================== 手柄控制舱（独立页面） ===================== -->
<div id="gpPage" aria-label="手柄控制舱">
  <div class="gp-head">
    <button class="gp-back" id="gpBack" title="返回主控台">← 返回</button>
    <div class="gp-title">手柄控制舱<small>GameSir Nova 2 · 蓝牙直连浏览器</small></div>
    <div class="spacer"></div>
    <span class="gp-status"><i class="dot" id="gpDot"></i><span id="gpTxt">未连接手柄</span></span>
  </div>

  <div class="gp-flex">
  <div class="gp-main">
    <!-- 左：手柄大图 + 电机输出 -->
    <div class="gp-col">
      <div class="gp-hero">
      <div class="gp-stage">
        <img class="gp-img" alt="手柄底图" src="data:image/png;base64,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">
        <svg class="gp-overlay" viewBox="0 0 1000 520" preserveAspectRatio="xMidYMid meet" aria-label="手柄按键热区">
          <circle class="gp-ring" cx="321" cy="177" r="46"/>
          <g id="gpKnobL" data-cx="321" data-cy="177" transform="translate(321,177)"><circle class="gp-knob" r="19"/></g>
          <circle class="gp-ring" cx="592" cy="281" r="46"/>
          <g id="gpKnobR" data-cx="592" data-cy="281" transform="translate(592,281)"><circle class="gp-knob" r="19"/></g>
          <circle class="gp-hot" id="gpDpad" cx="408" cy="286" r="54"/>
          <circle class="gp-hot" id="gpGuide" cx="500" cy="101" r="30"/>
          <circle class="gp-hot" id="gpView" cx="449" cy="174" r="17"/>
          <circle class="gp-hot gp-hot-menu" id="gpMenu" cx="552" cy="174" r="17"/>
          <circle class="gp-hot gp-hot-y" id="gpY" cx="685" cy="136" r="25"/>
          <circle class="gp-hot gp-hot-x" id="gpX" cx="636" cy="179" r="25"/>
          <circle class="gp-hot gp-hot-b" id="gpB" cx="725" cy="176" r="25"/>
          <circle class="gp-hot gp-hot-a" id="gpA" cx="679" cy="221" r="25"/>
        </svg>
      </div>
      </div>
      <div class="gp-card gp-card-motor">
        <h3>电机输出</h3>
        <div class="gp-motors">
          <div class="gp-motor"><div class="mini"><span>M0 左前</span><span class="val" id="gm0t">0%</span></div><div class="bar"><i id="gm0b"></i></div></div>
          <div class="gp-motor"><div class="mini"><span>M1 右前</span><span class="val" id="gm1t">0%</span></div><div class="bar"><i id="gm1b"></i></div></div>
          <div class="gp-motor"><div class="mini"><span>M2 右后</span><span class="val" id="gm2t">0%</span></div><div class="bar"><i id="gm2b"></i></div></div>
          <div class="gp-motor"><div class="mini"><span>M3 左后</span><span class="val" id="gm3t">0%</span></div><div class="bar"><i id="gm3b"></i></div></div>
        </div>
      </div>
    </div>

    <!-- 中：飞行状态 + 姿态球 -->
    <div class="gp-col">
      <div class="gp-card gp-card-status">
        <div class="gp-armrow">
          <span class="gp-arm" id="gpArmed">已上锁</span>
          <span class="gp-mode" id="gpModeTxt">--</span>
        </div>
        <div class="gp-state" id="gpStateTxt">未连接飞控</div>
        <div class="gp-stats4">
          <div class="gp-stat4"><span>离地高度</span><b id="gAlt">0.00</b><i>m</i></div>
          <div class="gp-stat4"><span>垂直速度</span><b id="gVz">0.00</b><i>m/s</i></div>
          <div class="gp-stat4"><span>电池</span><b id="gBatt">--</b><i>V</i></div>
          <div class="gp-stat4"><span>油门输出</span><b id="gThr">0</b><i>%</i></div>
        </div>
      </div>
      <div class="gp-card gp-card-att">
        <h3>姿态</h3>
        <div class="gp-attwrap"><canvas id="gpAtt"></canvas></div>
        <div class="gp-atttxt" id="gpAttTxt">--</div>
      </div>
    </div>

    <!-- 右：摇杆 + 按键 + 原始数据 -->
    <div class="gp-col">
      <div class="gp-card gp-card-sticks">
        <h3>实时摇杆</h3>
        <div class="gp-axes">
          <div class="gp-axis"><div class="lab">左 Y 油门速率</div><div class="v" id="axLy">0.00</div><div class="bar"><i id="barLy"></i></div></div>
          <div class="gp-axis"><div class="lab">左 X 偏航</div><div class="v" id="axLx">0.00</div><div class="bar"><i id="barLx"></i></div></div>
          <div class="gp-axis"><div class="lab">右 X 横滚</div><div class="v" id="axRx">0.00</div><div class="bar"><i id="barRx"></i></div></div>
          <div class="gp-axis"><div class="lab">右 Y 俯仰</div><div class="v" id="axRy">0.00</div><div class="bar"><i id="barRy"></i></div></div>
        </div>
      </div>

      <div class="gp-card gp-card-keys">
        <h3>按键状态</h3>
        <div class="gp-keylist">
          <div class="gp-key"><span class="b" id="kA">A</span>解锁 / 上锁<small>长按1s / 点按</small></div>
          <div class="gp-key"><span class="b" id="kB">B</span>急停<small>立即停桨</small></div>
          <div class="gp-key"><span class="b" id="kY">Y</span>缓降降落<small>触地自动上锁</small></div>
          <div class="gp-key"><span class="b" id="kX">X</span>油门清零<small>仅地面有效</small></div>
        </div>
      </div>

      <div class="gp-card gp-card-raw">
        <h3>原始数据</h3>
        <div class="gp-raw" id="gpRaw">未检测到手柄。请蓝牙连接后按任意键。</div>
        <div class="gp-cal" style="margin-top:10px">
          <button id="gpCalBtn" title="把所有摇杆放回中位后点击，记录为零点">校准中位</button>
          <button id="gpInvBtn" title="依次切换 左Y/右Y/左X/右X 方向">方向反转</button>
          <button id="gpCalReset" title="清除校准恢复默认">重置</button>
        </div>
      </div>
    </div>
  </div>
  </div>
</div>

<div class="overlay" id="overlay">
  <div class="box">
    <h3>未连接飞控</h3>
    <p>请先连接无人机热点 YaoKun_Drone，然后点击重新连接。</p>    <button class="primary" id="reconnect">重新连接</button>
  </div>
</div>

<div class="toast" id="toast" role="status" aria-live="polite"></div>

<script>
(function () {
  'use strict';

  // =====================================================================
  // 状态
  // =====================================================================
  const S = {
    ws: null,
    connected: false,
    lastRx: 0,
    lastTx: 0,
    latency: null,
    thr: 0,                 // 手动油门 0~1
    vzCmd: 0,               // 定高模式下的目标垂直速度 -1~1
    yaw: 0, roll: 0, pitch: 0,
    armReq: false,
    mode: 0,                // 0 手动 / 1 定高 / 2 起飞
    posOn: true,            // 定点总开关（H 键切换）
    hvState: 0,
    fine: false,
    keys: new Set(),
    tele: {},
    lastTick: performance.now(),
    lastModeSent: -1,
    lastCal: null,          // 上一次校准状态标签（避免 50Hz 刷 DOM）
    ledsOff: false,
    lastPvn: undefined,
    sm: {},                 // 显示层平滑缓存（仅影响观感，不影响固件控制）

    // ---- 游戏手柄（Gamepad API）----
    gpad: {
      connected: false,
      ready: false,
      index: -1,
      id: '',
      out: { yaw: 0, roll: 0, pitch: 0, rate: 0 },  // 归一化后控制量
      prevAx: [0, 0, 0, 0],
      btnPrev: [],                                  // 上一帧按键状态（边沿检测）
      cal: { cz: [0, 0, 0, 0], inv: [false, false, false, false] }, // 中位/反转
      armHoldT0: 0,                                 // A 长按计时
      armHolding: false
    },
    landing: null,          // Y 缓降降落状态 {active, manual}
    gpadFallback: null      // 手柄断连后的缓降状态 {active}
  };

  const $ = (id) => document.getElementById(id);
  const clamp = (v, a, b) => Math.min(b, Math.max(a, v));

  // ---------------------------------------------------------------------
  // 显示层平滑：网页数字跳得快，是传感器原始量每帧都在变，而飞控用的是
  //   卡尔曼滤波后的估计值。这里只对"显示"做一阶低通（EMA），让观感平稳，
  //   不改变任何控制输入。alpha 越小越平滑、但跟随越慢。
  //   10Hz 遥测下 alpha≈0.3 → 时间常数约 0.3s，既不糊掉真实动作也压住抖动。
  // ---------------------------------------------------------------------
  const SMOOTH_ALPHA = 0.30;
  function smooth(key, val, alpha) {
    if (typeof val !== 'number' || !isFinite(val)) return val;
    const a = (alpha === undefined) ? SMOOTH_ALPHA : alpha;
    const prev = S.sm[key];
    const out = (typeof prev === 'number') ? (prev + a * (val - prev)) : val;
    S.sm[key] = out;
    return out;
  }

  // #demo：不连接飞控，用模拟数据渲染界面（离线检查布局 / 教学演示）
  // 本地直接双击打开（file://）也自动进演示模式，方便先看界面
  // #demo 强制演示；file:// 本地打开演示；127.0.0.1 预览也演示（真实设备 IP 不受影响）
  const DEMO = location.hash === '#demo' || location.protocol === 'file:' || location.hostname === '127.0.0.1';

  // 航向显示：固件 yaw 来自陀螺积分，0 为任意起点（磁力计已移除），
  // 因此这是"相对航向"，只保证连续、不保证指北。
  // 若实测"右转时数字变小"，在地址后加 ?yawinv=1（或下面改成 true）即可反过来。
  // 实测（2026-12-09）：右偏航时固件 yaw 递减 → 航向需要取反才能"右转增大"。
  // 若哪天换了 IMU 方向导致相反，地址加 ?yawnormal=1 恢复不取反。
  const YAW_INVERT = !new URLSearchParams(location.search).has('yawnormal');
  let goffInited = false;   // 零点输入框是否已用固件值初始化过（之后不再被遥测覆盖）
  function yawToHeading(y) {
    const v = YAW_INVERT ? -y : y;
    return ((v % 360) + 360) % 360;   // 归一化到 0~360
  }

  // =====================================================================
  // WebSocket
  // =====================================================================
  function wsUrl() {
    const proto = location.protocol === 'https:' ? 'wss://' : 'ws://';
    // 本地打开 file:// 时手动指定飞控 IP
    const host = location.host && location.host !== '' ? location.host : '192.168.4.1';
    return proto + host + '/ws';
  }

  function connect() {
    if (DEMO) return;
    if (S.ws && (S.ws.readyState === 0 || S.ws.readyState === 1)) return;
    let ws;
    try { ws = new WebSocket(wsUrl()); } catch (e) { showOverlay(true); return; }
    S.ws = ws;

    ws.onopen = () => {
      S.connected = true;
      showOverlay(false);
      $('linkDot').className = 'dot on';
      $('linkTxt').textContent = '已连接';
      toast('已连接飞控');
      // 连接后立刻同步一次模式与配置（蜂鸣器/灯光/滤波器的真实值）
      S.lastModeSent = -1;
      send('GET');
      // 固件版本：/version 形如 "YaoKun_Drone_v2 v2.0 built Dec  9 2026 00:30:11"
      fetch('/version', { cache: 'no-store' })
        .then(r => r.text())
        .then(t => {
          const m = t.match(/built\s+(.+)$/);
          $('fwVer').textContent = m ? m[1] : t.slice(0, 24);
        })
        .catch(() => { $('fwVer').textContent = '?'; });
    };
    ws.onclose = () => {
      S.connected = false;
      S.armReq = false;
      $('linkDot').className = 'dot bad';
      $('linkTxt').textContent = '已断开';
      showOverlay(true);
      setTimeout(() => { if (!S.connected) connect(); }, 2000);
    };
    ws.onerror = () => {};
    ws.onmessage = (ev) => {
      S.lastRx = performance.now();
      let m;
      try { m = JSON.parse(ev.data); } catch (e) { return; }
      if (m.type === 'tel') { S.tele = m; updateTelemetry(m); }
      else if (m.type === 'cfg') { S.tele.cfg = m; applyCfg(m); }
      else if (m.type === 'ack') { handleAck(m); }
    };
  }

  function send(text) {
    if (!S.ws || S.ws.readyState !== 1) return;
    S.ws.send(text);
  }

  // =====================================================================
  // 遥测渲染
  // =====================================================================
  const MODE_NAMES = { 0: '手动', 1: '定高', 2: '起飞' };
  const HV_ST = {
    0: '关闭', 1: '定高中', 2: '无高度', 3: '倾角超限',
    4: '油门过低/未离地', 5: '已落地', 6: '起飞中', 7: '起飞中止'
  };
  const ALT_ST = { 0: '未就绪', 1: '正常', 2: '断流', 3: '故障' };

  function setDot(el, cls, text) {
    el.className = 'dot ' + cls;
  }

  function updateTelemetry(t) {
    S.tele = t;   // 保留最新一帧，供遥控台等次要 UI 读取
    const z = (t.hvz !== undefined) ? t.hvz : t.alt_m;
    const vz = (t.hvvz !== undefined) ? t.hvvz : t.vz;
    const zsp = t.hvzsp;
    const thr = (t.hvthr !== undefined) ? t.hvthr : t.m0;

    // 显示层平滑：仅用于展示，z/vz 原始值仍用于下面的门限判断
    const zDisp  = smooth('alt', z);
    const vzDisp = smooth('vz', vz);
    $('alt').textContent = (zDisp || 0).toFixed(2);
    $('vz').textContent = (vzDisp || 0).toFixed(2);
    $('altSp').textContent = (zsp !== undefined && zsp > 0) ? zsp.toFixed(2) : '--';
    const hdg = yawToHeading(t.yaw || 0);
    $('attTxt').textContent = `${(t.roll||0).toFixed(1)} / ${(t.pitch||0).toFixed(1)} / ${Math.round(hdg)}°`;
    $('loopHz').textContent = (t.loop_hz || 0).toFixed(0);

    const vb = t.vbatt;
    const vbTxt = (vb === null || vb === undefined) ? '--' : Number(vb).toFixed(2);
    $('batt').textContent = vbTxt;
    $('vbatt2').textContent = vbTxt;

    // 油门条
    const thrPct = clamp((thr || 0) * 100, 0, 100);
    $('thrBar').style.width = thrPct + '%';
    $('thrTxt').textContent = thrPct.toFixed(0) + '%';
    $('thrBarWrap').classList.toggle('hot', thrPct > 78);

    const hover = t.hvhover;
    $('hoverBar').style.width = clamp((hover || 0) * 100, 0, 100) + '%';
    $('hoverTxt').textContent = (hover ? (hover * 100).toFixed(0) + '%' : '--');

    // 传感器
    if (t.tof_p) {
      const sat = t.tof_sat === 1;   // 近端饱和：本机落地时镜头离地 10mm，属正常
      setDot($('tofDot'), (t.tof_ok || sat) ? 'on' : 'warn', '');
      const tofDisp = smooth('tof', t.tof_f, 0.40);
      $('tofTxt').textContent = sat ? '贴地' : (t.tof_ok ? (Math.round(tofDisp) + 'mm') : '无效');
    } else {
      setDot($('tofDot'), 'bad', '');
      $('tofTxt').textContent = '未装';
    }
    const ast = (t.hvast !== undefined) ? t.hvast : (t.alt_ok ? 1 : 0);
    setDot($('altDot'), ast === 1 ? 'on' : (ast === 2 ? 'warn' : 'bad'), '');
    $('altStateTxt').textContent = ALT_ST[ast] || '--';

    if (t.fl_p) {
      setDot($('flowDot'), (t.fl_ok || t.fl_vok) ? 'on' : 'warn', '');
      // q=表面质量（标定门限 25），后面是定点模块估计的前/右速度
      const pvXs = smooth('pvx', t.pvx);
      const pvYs = smooth('pvy', t.pvy);
      const pvx = (typeof pvXs === 'number') ? pvXs.toFixed(2) : '--';
      const pvy = (typeof pvYs === 'number') ? pvYs.toFixed(2) : '--';
      // 速度换算 v = 位移×常数×高度：高度≈0 时必然算不出速度，直接说清楚
      $('flowTxt').textContent = (z < 0.03)
        ? ('q' + t.fl_q + ' · 需抬高')
        : ('q' + t.fl_q + ' ' + pvx + '/' + pvy);
    } else {
      setDot($('flowDot'), 'bad', '');
      $('flowTxt').textContent = '未装';
    }
    if (t.hvbaro !== undefined) {
      setDot($('baroDot'), t.hvbaro > -900 ? 'on' : 'bad', '');
      $('baroTxt').textContent = (t.hvbaro > -900) ? (t.hvbaro.toFixed(2) + 'm') : '--';
    }

    // 模式与状态
    if (t.hvmode !== undefined) S.mode = t.hvmode;
    if (t.hvstate !== undefined) S.hvState = t.hvstate;
    renderModeButtons();
    const POS_ST = { 0: '', 1: ' · 定点待命', 2: ' · 定点锁定', 3: '', 4: ' · 光流丢失' };
    $('stateTxt').textContent = '状态：' + (t.armed ? '已解锁 · ' : '已上锁 · ') +
      (MODE_NAMES[S.mode] || '?') + ' / ' + (HV_ST[S.hvState] || '--') +
      (t.yh === 1 ? ' · 航向锁' : '') + (POS_ST[t.posst] || '') +
      (t.laon === 1 ? ' · 低空阻尼' : '');

    // ---- 同步到手柄控制舱（独立页面）----
    if ($('gpPage') && $('gpPage').classList.contains('show')) {
      const armEl = $('gpArmed');
      if (armEl) { armEl.textContent = t.armed ? '已解锁' : '已上锁'; armEl.classList.toggle('on', !!t.armed); }
      if ($('gpModeTxt')) $('gpModeTxt').textContent = (MODE_NAMES[S.mode] || '?') + ' · ' + (HV_ST[S.hvState] || '--');
      if ($('gpStateTxt')) $('gpStateTxt').textContent =
        (t.yh === 1 ? '航向锁 ' : '') + (POS_ST[t.posst] || '') + (t.laon === 1 ? ' 低空阻尼' : '') || '就绪';
      if ($('gAlt'))  $('gAlt').textContent  = (zDisp || 0).toFixed(2);
      if ($('gVz'))   $('gVz').textContent   = (vzDisp || 0).toFixed(2);
      if ($('gBatt')) $('gBatt').textContent = vbTxt;
      if ($('gThr'))  $('gThr').textContent  = (thrPct || 0).toFixed(0);
      for (let i = 0; i < 4; i++) {
        const v = clamp((t['m' + i] || 0) * 100, 0, 100);
        const gb = $('gm' + i + 'b'), gt = $('gm' + i + 't');
        if (gb) gb.style.width = v + '%';
        if (gt) gt.textContent = v.toFixed(0) + '%';
      }
      if ($('gpAtt')) { resizeGpAtt(); drawAttitudeOn(gpCvs, gpCtx, t.roll || 0, t.pitch || 0, hdg); }
      if ($('gpAttTxt')) $('gpAttTxt').textContent =
        `${(t.roll||0).toFixed(1)}° / ${(t.pitch||0).toFixed(1)}° / ${Math.round(hdg)}°`;
    }

    // 光流诊断
    if (t.fl_p) {
      $('fq').textContent = t.fl_q;
      // 位移也做轻平滑：标定 FLOWAXIS 时看方向符号依然清楚，只是不再逐帧闪
      const fdxS = Math.round(smooth('fdx', t.fl_dx, 0.35));
      const fdyS = Math.round(smooth('fdy', t.fl_dy, 0.35));
      $('fdx').textContent = (fdxS > 0 ? '+' : '') + fdxS;
      $('fdy').textContent = (fdyS > 0 ? '+' : '') + fdyS;
      const pvXs2 = smooth('fpvx', t.pvx);
      const pvYs2 = smooth('fpvy', t.pvy);
      const pv = (typeof pvXs2 === 'number' && typeof pvYs2 === 'number')
        ? (pvXs2.toFixed(2) + ' / ' + pvYs2.toFixed(2)) : '--';
      $('fpv').textContent = pv;
      const n = (t.pvn !== undefined) ? t.pvn : 0;
      // 观测帧数在增长 = 估计器在跑；一直不变 = 没有可用观测
      const growing = (S.lastPvn !== undefined && n !== S.lastPvn);
      S.lastPvn = n;
      $('fpvn').textContent = '观测 ' + n + (growing ? ' ↑' : ' 停');
      $('fpvn').className = 'badge ' + (growing ? 'on' : 'warn');
      const zz = (typeof z === 'number') ? z : 0;
      $('fz').textContent = zz.toFixed(3);
      const zok = zz >= 0.03;
      $('fzok').textContent = zok ? '可换算' : '太低，需 >30mm';
      $('fzok').className = 'badge ' + (zok ? 'on' : 'bad');
    } else {
      $('fq').textContent = '--';
      $('fdx').textContent = '--';
      $('fdy').textContent = '--';
      $('fpv').textContent = '--';
      $('fpvn').textContent = '未装';
      $('fpvn').className = 'badge bad';
      $('fz').textContent = '--';
      $('fzok').textContent = '--';
      $('fzok').className = 'badge';
    }

    // 姿态校准状态（固件只在上电/校准后短时给出非 IDLE）
    if (t.cal !== undefined && t.cal !== S.lastCal) {
      S.lastCal = t.cal;
      setCalBadge(t.cal);
    }
    if (t.roll !== undefined) $('calRoll').textContent = (t.roll || 0).toFixed(1);
    if (t.pitch !== undefined) $('calPitch').textContent = (t.pitch || 0).toFixed(1);
    if (t.yaw !== undefined) $('calYaw').textContent = Math.round(yawToHeading(t.yaw || 0));
    if (t.hvgoff !== undefined) {
      $('goffBadge').textContent = t.hvgoff.toFixed(0) + ' mm';
      $('goffBadge').className = 'badge';
      // ⚠️ 只在第一次收到遥测时填一次输入框。
      // 原来每帧都回填：你输完数字点"应用"的瞬间输入框已失焦，
      // 50ms 一帧的遥测会先把值刷回旧值，于是发出去的还是老数字（"改不动"）。
      if (!goffInited) { $('goffIn').value = t.hvgoff.toFixed(0); goffInited = true; }
    }

    // 定点状态与相对锁定点的位移
    const posPill = $('posPill');
    if (t.posst !== undefined && t.posst > 0) {
      posPill.style.display = '';
      setDot($('posDot'), t.posst === 2 ? 'on' : (t.posst === 4 ? 'bad' : 'warn'), '');
      $('posTxt').textContent = t.posst === 2
        ? (t.posx.toFixed(2) + '/' + t.posy.toFixed(2) + ' m')
        : ({ 1: '待命', 4: '丢失' }[t.posst] || '--');
    } else {
      posPill.style.display = 'none';
    }

    // 高度带（0~2m 映射）
    const maxZ = 1.0;
    const hPct = clamp((z || 0) / maxZ * 100, 0, 100);
    $('tapeFill').style.height = hPct + '%';
    $('tapeNow').style.bottom = hPct + '%';
    $('tapeNow').textContent = (z || 0).toFixed(2);
    if (zsp > 0) {
      $('tapeTarget').style.display = 'block';
      $('tapeTarget').style.bottom = clamp(zsp / maxZ * 100, 0, 100) + '%';
    } else {
      $('tapeTarget').style.display = 'none';
    }

    for (let i = 0; i < 4; i++) {
      const v = clamp((t['m' + i] || 0) * 100, 0, 100);
      const b = $('m' + i + 'b'), x = $('m' + i + 't');
      if (b) b.style.width = v + '%';
      if (x) x.textContent = v.toFixed(0) + '%';
    }

    drawAttitude(t.roll || 0, t.pitch || 0, hdg);

    // 延迟
    if (S.lastRx) {
      const lat = Math.round(performance.now() - S.lastRx);
      S.latency = lat;
      $('latency').textContent = lat;
    }
  }

  // =====================================================================
  // 姿态球
  // =====================================================================
  const cvs = $('att');
  const ctx = cvs.getContext('2d');
  function resizeCanvas() {
    const r = cvs.getBoundingClientRect();
    if (r.width < 2 || r.height < 2) return;   // 布局还没完成，等下一帧
    const dpr = window.devicePixelRatio || 1;
    const w = Math.round(r.width * dpr);
    const h = Math.round(r.height * dpr);
    if (cvs.width === w && cvs.height === h) return;
    cvs.width = w;
    cvs.height = h;
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    drawAttitude(0, 0);
  }

  function drawAttitudeOn(cv, ct, rollDeg, pitchDeg, hdgDeg) {
    const r = cv.getBoundingClientRect();
    const w = r.width, h = r.height;
    if (w < 10 || h < 10) return;
    const cx = w / 2, cy = h / 2;
    const R = Math.min(w, h) * 0.42;

    ct.clearRect(0, 0, w, h);

    // 背景网格
    ct.save();
    ct.beginPath();
    ct.arc(cx, cy, R, 0, Math.PI * 2);
    ct.clip();

    ct.translate(cx, cy);
    // 滚转：固件约定 roll>0 = 右倾。右倾时天空向左移、地平线呈"/"（左低右高），
    // 在 canvas（y 向下）里就是顺时针 → 正角度。（2026-12-08 修正：原来多了负号，方向反了）
    ct.rotate(rollDeg * Math.PI / 180);
    const pitchPx = clamp(pitchDeg, -90, 90) * (R / 45);
    ct.translate(0, pitchPx);

    // 天空
    const sky = ct.createLinearGradient(0, -R * 2, 0, 0);
    sky.addColorStop(0, '#0e2a44');
    sky.addColorStop(1, '#1d4f74');
    ct.fillStyle = sky;
    ct.fillRect(-R * 2, -R * 2, R * 4, R * 2);

    // 地面
    const gnd = ct.createLinearGradient(0, 0, 0, R * 2);
    gnd.addColorStop(0, '#3b2a12');
    gnd.addColorStop(1, '#181209');
    ct.fillStyle = gnd;
    ct.fillRect(-R * 2, 0, R * 4, R * 2);

    // 地平线
    ct.strokeStyle = '#e2e8f0';
    ct.lineWidth = 2;
    ct.beginPath();
    ct.moveTo(-R * 2, 0);
    ct.lineTo(R * 2, 0);
    ct.stroke();

    // 俯仰刻度
    ct.strokeStyle = 'rgba(226,232,240,.55)';
    ct.fillStyle = 'rgba(226,232,240,.75)';
    ct.lineWidth = 1;
    ct.font = '10px ui-monospace, monospace';
    ct.textAlign = 'center';
    for (let d = -40; d <= 40; d += 10) {
      if (d === 0) continue;
      const y = -d * (R / 45);
      const half = (d % 20 === 0) ? R * 0.42 : R * 0.24;
      ct.beginPath();
      ct.moveTo(-half, y);
      ct.lineTo(half, y);
      ct.stroke();
      if (d % 20 === 0) ct.fillText(Math.abs(d), 0, y - 3);
    }
    ct.restore();

    // 外圈
    ct.beginPath();
    ct.arc(cx, cy, R, 0, Math.PI * 2);
    ct.strokeStyle = '#1e2836';
    ct.lineWidth = 8;
    ct.stroke();
    ct.beginPath();
    ct.arc(cx, cy, R, 0, Math.PI * 2);
    ct.strokeStyle = '#2a3a4e';
    ct.lineWidth = 1;
    ct.stroke();

    // 固定机标
    ct.strokeStyle = '#fbbf24';
    ct.lineWidth = 2.5;
    ct.beginPath();
    ct.moveTo(cx - R * 0.42, cy);
    ct.lineTo(cx - R * 0.12, cy);
    ct.moveTo(cx + R * 0.12, cy);
    ct.lineTo(cx + R * 0.42, cy);
    ct.stroke();
    ct.beginPath();
    ct.arc(cx, cy, 3, 0, Math.PI * 2);
    ct.fillStyle = '#fbbf24';
    ct.fill();

    // 顶部航向
    ct.fillStyle = '#7d8da3';
    ct.font = '11px ui-monospace, monospace';
    ct.textAlign = 'center';
    const hdgNow = (typeof hdgDeg === 'number')
      ? hdgDeg
      : yawToHeading((S.tele && S.tele.yaw) ? S.tele.yaw : 0);
    ct.fillText('机头 ' + String(Math.round(hdgNow)).padStart(3, '0') + '°', cx, cy - R - 6);
  }
  // 主控台姿态球（沿用原调用点）
  function drawAttitude(rollDeg, pitchDeg, hdgDeg) {
    drawAttitudeOn(cvs, ctx, rollDeg, pitchDeg, hdgDeg);
  }

  // 手柄控制舱姿态球（独立 canvas）
  const gpCvs = $('gpAtt');
  const gpCtx = gpCvs ? gpCvs.getContext('2d') : null;
  function resizeGpAtt() {
    if (!gpCvs || !gpCtx) return;
    const r = gpCvs.getBoundingClientRect();
    if (r.width < 4 || r.height < 4) return;
    const dpr = window.devicePixelRatio || 1;
    const w = Math.round(r.width * dpr), hh = Math.round(r.height * dpr);
    if (gpCvs.width === w && gpCvs.height === hh) return;
    gpCvs.width = w; gpCvs.height = hh;
    gpCtx.setTransform(dpr, 0, 0, dpr, 0, 0);
  }

  // =====================================================================
  // 模式/按钮
  // =====================================================================
  function renderModeButtons() {
    $('modeManual').classList.toggle('on', S.mode === 0);
    $('modeAlt').classList.toggle('on', S.mode === 1);
    $('modeTakeoff').classList.toggle('on', S.mode === 2);
  }

  function requestMode(m) {
    const armed = !!(S.tele && S.tele.armed);
    if (m !== 0 && !armed) { toast('未解锁：先长按“解锁”，再切模式', true); return; }
    S.mode = m;
    S.lastModeSent = m;
    send('HVMODE,' + m);
    renderModeButtons();
    toast('请求模式：' + (MODE_NAMES[m] || m));
  }

  // 定点开关（与 H 键等价）：发 POSHOLD,0/1
  function renderPosBtn() {
    const b = $('posBtn');
    b.textContent = S.posOn ? '开' : '关';
    b.classList.toggle('on', S.posOn);
  }
  $('posBtn').onclick = () => {
    S.posOn = !S.posOn;
    if (S.connected && !DEMO) send('POSHOLD,' + (S.posOn ? 1 : 0));
    renderPosBtn();
    toast(S.posOn ? '定点已开启（离地 >9cm 自动接管）' : '定点已关闭');
  };

  $('modeManual').onclick = () => requestMode(0);
  $('modeAlt').onclick = () => requestMode(1);
  $('modeTakeoff').onclick = () => requestMode(2);

  // 解锁：需要长按 1s，避免误触（固件要求连续 arm 请求 800ms）
  let armTimer = null;
  function startArmHold(e) {
    e.preventDefault();
    if (S.armReq) { // 已解锁 → 点击即上锁
      S.armReq = false;
      send('C,0,0,0,0,0');
      $('armBtn').textContent = '长按解锁';
      $('armBtn').classList.remove('on');
      return;
    }
    // 解锁前必须油门归零、杆回中，否则固件会一直拒绝（表现为"按了没反应"）
    S.thr = 0; S.roll = S.pitch = S.yaw = 0; S.vzCmd = 0;
    $('armBtn').textContent = '保持中…';
    armTimer = setTimeout(() => {
      S.armReq = true;
      $('armBtn').textContent = '已解锁（点击上锁）';
      $('armBtn').classList.add('on');
      toast('解锁请求已发送');
    }, 1000);
  }
  function cancelArmHold() {
    if (armTimer) { clearTimeout(armTimer); armTimer = null; }
    if (!S.armReq) $('armBtn').textContent = '长按解锁';
  }
  $('armBtn').addEventListener('pointerdown', startArmHold);
  $('armBtn').addEventListener('pointerup', cancelArmHold);
  $('armBtn').addEventListener('pointerleave', cancelArmHold);

  $('killBtn').onclick = () => {
    send('K');
    S.armReq = false;
    S.thr = 0;
    $('armBtn').textContent = '长按解锁';
    $('armBtn').classList.remove('on');
    toast('紧急停止已发送', true);
  };

  // 解除急停锁：清除固件端 KILL 锁存（飞行中固件会拒绝）
  $('clearKillBtn').onclick = () => {
    if (!confirm('确认解除急停锁定？\n解除后需重新长按解锁，且须机身水平、油门归零。')) return;
    if (!S.connected) { toast('未连接飞控', true); return; }
    send('KCLR');
    toast('已解除急停锁，请重新长按解锁', true);
  };

  $('reconnect').onclick = () => { connect(); };

  // 调试命令：直接把原始报文发给飞控（标定/开关用，不必连串口）
  const cmdInput = $('cmdInput');
  function sendCmd() {
    const text = (cmdInput.value || '').trim();
    if (!text) return;
    if (!S.connected) { toast('未连接飞控', true); return; }
    send(text);
    toast('已发送：' + text);
    cmdInput.value = '';
  }
  $('cmdSend').onclick = sendCmd;
  cmdInput.addEventListener('keydown', (e) => {
    if (e.key === 'Enter') { e.preventDefault(); sendCmd(); }
    e.stopPropagation();   // 避免 WASD 被飞行按键拦截
  });

  // =====================================================================
  // 校准 / 电机测试 / 蜂鸣器 / 灯光
  // =====================================================================
  function needConn() {
    if (!S.connected) { toast('未连接飞控', true); return false; }
    if (DEMO) { toast('演示模式：命令未发送'); return false; }
    return true;
  }

  const CAL_TXT = {
    IDLE:  ['空闲', ''],
    LEVEL: ['水平校准完成', 'on'],
    GYRO:  ['陀螺校准完成', 'on'],
    FAIL:  ['失败（已解锁？先上锁）', 'bad']
  };
  function setCalBadge(state) {
    const row = CAL_TXT[state] || ['--', ''];
    const b = $('calBadge');
    b.textContent = row[0];
    b.className = 'badge ' + row[1];
    // 校准期间锁住按钮：固件只在上锁且静止时才做，连点没有意义
    const busy = (state === 'LEVEL' || state === 'GYRO');
    $('calLevel').disabled = busy;
    $('calGyro').disabled = busy;
  }

  $('calLevel').onclick = () => {
    if (!needConn()) return;
    if (S.armReq) { toast('先上锁再校准', true); return; }
    send('CAL,LEVEL');
    toast('水平校准：把飞机放平，别碰');
  };
  $('goffSet').onclick = () => {
    if (!needConn()) return;
    const mm = clamp(Number($('goffIn').value) || 10, 4, 200);
    $('goffIn').value = mm;
    send('HVGOFF,SET,' + mm);
    $('goffIn').value = mm;      // 立即回显，避免以为没生效
    goffInited = true;           // 锁定，不再被遥测回填覆盖
    toast('TOF 零点设为 ' + mm + ' mm（看串口 HV ground set OK）');
  };

  $('calGyro').onclick = () => {
    if (!needConn()) return;
    if (S.armReq) { toast('先上锁再校准', true); return; }
    send('CAL,GYRO');
    toast('陀螺校准：保持静止约 2 秒');
  };

  // ---- 电机测试 ----
  document.querySelectorAll('[data-mt]').forEach(btn => {
    btn.onclick = () => {
      if (!needConn()) return;
      if (S.armReq) { toast('已解锁，电机测试被拒；先上锁', true); return; }
      if (S.thr > 0.05) { toast('先把油门归零（按 R）', true); return; }
      const idx = Number(btn.dataset.mt);
      const thr = clamp(Number($('mtThr').value) || 0.12, 0.02, 0.20);
      const ms  = clamp(Math.round(Number($('mtMs').value) || 600), 100, 2000);
      $('mtThr').value = thr.toFixed(2);
      $('mtMs').value = ms;
      send('MTEST,' + idx + ',' + thr.toFixed(2) + ',' + ms);
    };
  });
  $('mtStop').onclick = () => {
    if (!needConn()) return;
    send('MTEST,STOP');
  };

  // ---- 电机配平：M1~M4 单路增益（0.75~1.60，松手下发并存 NVS）----
  // 实机编号 M1=右前 M2=右后 M3=左后 M4=左前（与电机测试按钮一致）
  const MG_SLIDERS = ['mg1', 'mg2', 'mg3', 'mg4'];
  MG_SLIDERS.forEach((id, i) => {
    const el = $(id), out = $(id + 't');
    if (!el) return;
    el.oninput = () => { if (out) out.textContent = Number(el.value).toFixed(2); };
    el.onchange = () => {
      if (!needConn()) return;
      const g = Number(el.value).toFixed(2);
      if (out) out.textContent = g;
      send('MGAIN,' + (i + 1) + ',' + g);
      toast('M' + (i + 1) + ' 增益 ' + g);
    };
  });
  $('mgReset').onclick = () => {
    if (!needConn()) return;
    MG_SLIDERS.forEach((id, i) => {
      const el = $(id), out = $(id + 't');
      if (el) el.value = 1;
      if (out) out.textContent = '1.00';
      send('MGAIN,' + (i + 1) + ',1.00');
    });
    toast('四路增益已复位 1.00');
  };

  // ---- 蜂鸣器 ----
  $('buzOn').onchange = () => {
    if (!needConn()) return;
    send('BUZZER_MUTE,' + ($('buzOn').checked ? 0 : 1));
  };
  const buzVol = $('buzVol');
  buzVol.oninput = () => { $('buzVolTxt').textContent = buzVol.value; };
  buzVol.onchange = () => { if (needConn()) send('BUZZER_VOLUME,' + buzVol.value); };
  const buzRep = $('buzRep');
  buzRep.oninput = () => { $('buzRepTxt').textContent = buzRep.value; };
  buzRep.onchange = () => { if (needConn()) send('TAKEOFF_REPEAT,' + buzRep.value); };

  // ---- 灯光 ----
  $('ledBtn').onclick = () => {
    if (!needConn()) return;
    S.ledsOff = !S.ledsOff;
    send('LEDS_OFF,' + (S.ledsOff ? 1 : 0));
    renderLeds();
  };
  function renderLeds() {
    const b = $('ledBadge');
    $('ledBtn').textContent = S.ledsOff ? '开启全部灯光' : '关闭全部灯光';
    b.textContent = S.ledsOff ? '已关闭' : '正常';
    b.className = 'badge ' + (S.ledsOff ? 'warn' : 'on');
  }

  // ---- 姿态滤波器 ----
  $('imuSel').onchange = () => {
    if (!needConn()) return;
    if (S.armReq) { toast('上锁状态才能切换滤波器', true); return; }
    send('CFG,IMU_FILTER,' + $('imuSel').value);
  };

  // ---- 配置回读（连接后 GET）----
  function applyCfg(c) {
    if (c.buzzer_mute !== undefined) {
      $('buzOn').checked = !c.buzzer_mute;
      const b = $('buzBadge');
      b.textContent = c.buzzer_mute ? '静音' : '启用';
      b.className = 'badge ' + (c.buzzer_mute ? 'warn' : 'on');
    }
    if (c.buzzer_volume !== undefined) {
      buzVol.value = c.buzzer_volume;
      $('buzVolTxt').textContent = c.buzzer_volume;
    }
    if (c.takeoff_repeat !== undefined) {
      buzRep.value = c.takeoff_repeat;
      $('buzRepTxt').textContent = c.takeoff_repeat;
    }
    if (c.leds_off !== undefined) { S.ledsOff = !!c.leds_off; renderLeds(); }
    if (c.imu_filter !== undefined) $('imuSel').value = c.imu_filter;
    // 电机配平：固件 mg0=左前M4 / mg1=右前M1 / mg2=右后M2 / mg3=左后M3
    const mgMap = { mg0: 'mg4', mg1: 'mg1', mg2: 'mg2', mg3: 'mg3' };
    Object.keys(mgMap).forEach(k => {
      if (c[k] === undefined) return;
      const id = mgMap[k], el = $(id), out = $(id + 't');
      if (!el) return;
      el.value = c[k];
      if (out) out.textContent = Number(c[k]).toFixed(2);
    });
  }

  // ---- 应答翻译（固件只回英文码，界面给原因）----
  const ACK_FAIL = {
    ARMED: '已解锁，请先上锁',
    NOT_ARMED: '未解锁',
    RC_ACTIVE: '油门未归零 / 杆未松',
    MOTOR_FAIL: '电机故障（检查接线）',
    BAD_IDX: '电机编号错',
    RANGE: '数值超范围',
    BAD: '命令格式错',
    QUEUED: '已排队'
  };
  function handleAck(m) {
    const op = m.op || '';
    const ok = m.ok !== 0;

    // 外设开关：用固件回的真实状态覆盖本地猜测（固件可能会被夹紧/拒绝）
    if (ok && op === 'BUZZER_MUTE') {
      const muted = (m.msg === 'MUTED');
      $('buzOn').checked = !muted;
      const b = $('buzBadge');
      b.textContent = muted ? '静音' : '启用';
      b.className = 'badge ' + (muted ? 'warn' : 'on');
      toast(muted ? '蜂鸣器已静音' : '蜂鸣器已启用');
      return;
    }
    if (ok && op === 'LEDS_OFF') {
      S.ledsOff = (m.msg === 'OFF');
      renderLeds();
      toast(S.ledsOff ? '状态灯已关闭' : '状态灯已开启');
      return;
    }
    if (ok && op === 'BUZZER_VOLUME') { toast('音量已设为 ' + buzVol.value); return; }
    if (ok && op === 'TAKEOFF_REPEAT') { toast('起飞音效 ' + buzRep.value + ' 次'); return; }
    if (ok && op === 'CFG') { toast('滤波器已切换（下次上电解算生效）'); return; }
    if (op === 'GET') return;
    if (op === 'CAL') {
      if (!ok) { toast('校准被拒：' + (ACK_FAIL[m.msg] || m.msg), true); return; }
      toast(m.tag === 'LEVEL' ? '水平校准完成，已保存' : '陀螺校准完成，已保存');
      return;
    }
    if (op === 'MTEST') {
      if (!ok) { toast('电机测试被拒：' + (ACK_FAIL[m.msg] || m.msg), true); return; }
      toast(m.msg === 'STOP' || m.tag === 'STOP' ? '电机测试已停止' : ('电机 M' + m.tag + ' 测试中'));
      return;
    }
    if (m.msg) toast(op + '：' + (ok ? m.msg : (ACK_FAIL[m.msg] || m.msg)), !ok);
  }

  // =====================================================================
  // 键盘
  // =====================================================================
  const CONTROL_KEYS = new Set([
    'KeyW','KeyA','KeyS','KeyD','ArrowUp','ArrowDown','ArrowLeft','ArrowRight',
    'Space','KeyF','KeyT','KeyH','KeyR','Escape','ShiftLeft','ShiftRight'
  ]);

  function isEditable(el) {
    if (!el) return false;
    if (el.isContentEditable) return true;
    const tag = el.tagName;
    return tag === 'INPUT' || tag === 'TEXTAREA' || tag === 'SELECT';
  }

  window.addEventListener('keydown', (e) => {
    if (isEditable(e.target)) return;
    if (e.key === '?') {
      e.preventDefault();
      toast('W/S 升降 · A/D 偏航 · 方向键平移 · F 定高 · H 定点 · T 起飞 · 空格急停');
      return;
    }
    if (!CONTROL_KEYS.has(e.code)) return;
    e.preventDefault();
    if (e.code === 'ShiftLeft' || e.code === 'ShiftRight') { S.fine = true; return; }
    if (e.repeat) return;

    if (e.code === 'Space') { $('killBtn').click(); return; }
    if (e.code === 'KeyF') { requestMode(S.mode === 1 ? 0 : 1); return; }
    if (e.code === 'KeyT') { requestMode(2); return; }
    if (e.code === 'KeyR') { S.thr = 0; toast('油门归零'); return; }
    if (e.code === 'Escape') { S.armReq = false; send('C,0,0,0,0,0'); toast('已上锁'); return; }
    if (e.code === 'KeyH') {
      S.posOn = !S.posOn;
      send('POSHOLD,' + (S.posOn ? 1 : 0));
      renderPosBtn();
      toast(S.posOn ? '定点已开启（离地 >9cm 自动接管）' : '定点已关闭');
      return;
    }
    S.keys.add(e.code);
    highlight(e.code, true);
  });

  window.addEventListener('keyup', (e) => {
    if (e.code === 'ShiftLeft' || e.code === 'ShiftRight') { S.fine = false; return; }
    S.keys.delete(e.code);
    highlight(e.code, false);
  });

  function highlight(code, on) {
    document.querySelectorAll('.key[data-k="' + code + '"]').forEach(el => {
      el.classList.toggle('active', on);
    });
  }

  function clearKeys() {
    S.keys.clear();
    document.querySelectorAll('.key.active').forEach(el => el.classList.remove('active'));
  }
  window.addEventListener('blur', clearKeys);
  document.addEventListener('visibilitychange', () => { if (document.hidden) clearKeys(); });

  // =====================================================================
  // 50Hz 主循环：按键 → 控制量 → 发送
  // =====================================================================
  const THR_RATE = 0.30;      // 油门/秒（2026-12-13: 0.55→0.30，满行程约 3.3s，防一碰就飞）
  const THR_RATE_FINE = 0.10; // Shift 细调

  function tick() {
    const now = performance.now();
    const dt = clamp((now - S.lastTick) / 1000, 0, 0.1);
    S.lastTick = now;

    const keys = S.keys;
    const fine = S.fine ? 0.4 : 1.0;

    // 方向输入（与固件语义对齐：yaw>0 左转，pitch>0 抬头，roll>0 右倾）
    // 优先级：游戏手柄 > 触屏遥控台 > 键盘
    const padOn = !!(S.pad && S.pad.on);
    const gpOn  = S.gpad.connected && S.gpad.ready;
    let yaw, roll, pitch, thrRate;
    if (gpOn) {
      yaw = S.gpad.out.yaw; roll = S.gpad.out.roll; pitch = S.gpad.out.pitch;
      thrRate = S.gpad.out.rate;
    } else if (padOn) {
      yaw = S.pad.yaw; roll = S.pad.roll; pitch = S.pad.pitch; thrRate = S.pad.rate;
    } else {
      yaw = (keys.has('KeyA') ? 1 : 0) - (keys.has('KeyD') ? 1 : 0);
      roll = (keys.has('ArrowRight') ? 1 : 0) - (keys.has('ArrowLeft') ? 1 : 0);
      pitch = (keys.has('ArrowDown') ? 1 : 0) - (keys.has('ArrowUp') ? 1 : 0);
      thrRate = (keys.has('KeyW') ? 1 : 0) - (keys.has('KeyS') ? 1 : 0);
    }

    // 定高模式下方向量降权，避免"一按就冲出去"
    if (S.mode === 1) {
      roll = roll * 0.7; pitch = pitch * 0.7;
    }
    S.roll = roll; S.pitch = pitch; S.yaw = yaw;

    // ---- 缓降降落（Y 键触发）优先接管油门 ----
    if (S.landing && S.landing.active) {
      landingStep(dt);
    } else if (gpOn || padOn) {
      // 纵轴是"油门速率"而不是绝对位置：回中就停住，不会越推越猛
      if (S.mode === 1) {
        S.vzCmd = clamp(thrRate, -1, 1) * 0.8;
      } else {
        S.vzCmd = 0;
        const rate = (S.fine ? THR_RATE_FINE : THR_RATE) * dt;
        S.thr = clamp(S.thr + thrRate * rate, 0, 1);
      }
    } else {
      // W/S：手动模式调油门；定高模式给目标垂直速度
      if (S.mode === 1) {
        S.vzCmd = clamp(thrRate, -1, 1) * 0.8;
      } else {
        S.vzCmd = 0;
        if (thrRate !== 0) {
          const rate = (S.fine ? THR_RATE_FINE : THR_RATE) * dt;
          S.thr = clamp(S.thr + thrRate * rate, 0, 1);
        }
      }
    }

    // 手柄断连缓降兜底（不立即停桨）
    if (S.gpadFallback && S.gpadFallback.active) gpadFallbackStep(dt);

    // 未连接时才用本地油门值占位；连接后由遥测驱动，避免与"实际输出"混淆
    if (!S.connected) $('thrTxt').textContent = (S.thr * 100).toFixed(0) + '%';

    if (!S.connected) return;

    // 模式变更只在变化时发一次，避免刷屏
    if (S.mode !== S.lastModeSent) {
      send('HVMODE,' + S.mode);
      S.lastModeSent = S.mode;
    }
    // 定高模式下 20Hz 发速度指令
    if (S.mode === 1) {
      send('VZ,' + S.vzCmd.toFixed(2));
    }

    const armFlag = S.armReq ? 1 : 0;
    // 解锁前必须保持油门 0，否则固件拒绝
    const thrOut = S.armReq ? S.thr : Math.min(S.thr, 0.0);
    send(`C,${thrOut.toFixed(3)},${fine * S.roll},${fine * S.pitch},${S.yaw},${armFlag}`);

    S.lastTx = now;
  }

  setInterval(tick, 20);
  // 未解锁时持续发 C 包，让固件保持 arm 请求（固件要求连续 800ms）
  setInterval(() => {
    if (S.connected && S.armReq && S.ws && S.ws.readyState === 1) {
      // tick 里已经发过，这里只兜底防止定时器漂移
    }
  }, 500);

  // =====================================================================
  // UI 辅助
  // =====================================================================
  let toastTimer = null;
  function toast(msg, bad) {
    const el = $('toast');
    el.textContent = msg;
    el.classList.toggle('bad', !!bad);
    el.classList.add('show');
    if (toastTimer) clearTimeout(toastTimer);
    toastTimer = setTimeout(() => el.classList.remove('show'), 2200);
  }
  function showOverlay(v) { $('overlay').classList.toggle('show', v); }

  // 高度带刻度
  (function buildTicks() {
    const tape = $('tape');
    for (let i = 0; i <= 4; i++) {
      const d = document.createElement('div');
      d.className = 'tick';
      d.style.bottom = (i * 25) + '%';
      // 数字统一放在右侧刻度列，带内只留刻度线，避免重复
      tape.appendChild(d);
    }
  })();

  window.addEventListener('resize', () => { resizeCanvas(); });
  // 卡片是自适应高度的，用 ResizeObserver 比 window.resize 更可靠
  if (window.ResizeObserver) {
    new ResizeObserver(() => resizeCanvas()).observe(cvs.parentElement);
  }
  requestAnimationFrame(() => requestAnimationFrame(resizeCanvas));
  renderModeButtons();
  renderPosBtn();

  if (DEMO) {
    // 模拟遥测：1 个正弦高度曲线 + 稳定的姿态
    S.connected = true;
    showOverlay(false);
    $('linkDot').className = 'dot on';
    $('linkTxt').textContent = '演示模式';
    S.mode = 1; S.armReq = true;
    $('armBtn').textContent = '已解锁（点击上锁）';
    $('armBtn').classList.add('on');
    applyCfg({ buzzer_mute: 0, buzzer_volume: 60, takeoff_repeat: 3, leds_off: 0, imu_filter: 1 });
    setCalBadge('IDLE');
    let t0 = performance.now();
    setInterval(() => {
      const tt = (performance.now() - t0) / 1000;
      const z = 0.31 + 0.012 * Math.sin(tt * 1.7) + 0.004 * Math.sin(tt * 6.1);
      updateTelemetry({
        roll: 2.1 * Math.sin(tt * 0.7), pitch: -1.4 * Math.cos(tt * 0.9), yaw: -37,
        hvz: z, hvvz: 0.012 * 1.7 * Math.cos(tt * 1.7), hvzsp: 0.35,
        hvthr: 0.47 + 0.02 * Math.sin(tt * 1.7), hvhover: 0.46, hvstate: 1, hvmode: 1,
        tof_p: 1, tof_ok: 1, tof_f: Math.round((z + 0.01) * 1000),   // 演示数据与默认零点 10mm 一致
        alt_ok: 1, hvast: 1, fl_p: 1, fl_vok: 1, fl_vx: 0.03, fl_vy: -0.02,
        hvbaro: 0.02, armed: 1, loop_hz: 498, vbatt: 3.98, msg: 'ARMED', cal: 'IDLE', hvgoff: 10,
        m0: 0.49, m1: 0.47, m2: 0.46, m3: 0.48,
        posst: 2, posx: 0.02, posy: -0.01, pvx: 0.03, pvy: -0.02, fl_q: 78, fl_dx: 4, fl_dy: -3, pvn: 1000 + Math.floor(tt * 50)
      });
      $('latency').textContent = '20';
    }, 100);
  } else {
    showOverlay(true);
    connect();
  }

  // =====================================================================
  // 手机横屏遥控台：虚拟双摇杆 + 精简 HUD
  //   左摇杆 纵: 油门速率（手动）/ 目标垂速（定高）；横: 偏航
  //   右摇杆 纵: 俯仰；横: 横滚
  //   纵轴用"速率"而不是绝对位置：手指滑出摇杆范围或离开屏幕时，
  //   油门停在当前值，不会突然掉高或窜高。
  // =====================================================================
  S.pad = { on: false, yaw: 0, roll: 0, pitch: 0, rate: 0 };
  const PAD = $('pad');

  // 布局：竖屏 = 中间 HUD 占满一行 + 两个摇杆并排置底；横屏 = 左/中/右三列。
  // 用内联样式而不是媒体查询，避免被其它 .pad-* 规则覆盖。
  function padLayout() {
    const body = document.querySelector('.pad-body');
    const center = document.querySelector('.pad-center');
    if (!body) return;
    const portrait = window.innerHeight > window.innerWidth;
    const L = document.getElementById('stickL') && document.getElementById('stickL').parentElement;
    const R = document.getElementById('stickR') && document.getElementById('stickR').parentElement;
    if (portrait) {
      // 显式行列定位，避免自动排版把摇杆挤成一列
      body.style.display = 'grid';
      body.style.gridTemplateColumns = '1fr 1fr';
      body.style.gridTemplateRows = 'auto 1fr auto';
      body.style.alignItems = 'center';
      body.style.gap = '6px 10px';
      if (L) L.style.gridArea = '3 / 1';
      if (R) R.style.gridArea = '3 / 2';
      if (center) center.style.gridArea = '2 / 1 / 3 / 3';
    } else {
      body.style.display = 'grid';
      body.style.gridTemplateColumns = 'minmax(0,1fr) minmax(0,1.05fr) minmax(0,1fr)';
      body.style.gridTemplateRows = '';
      body.style.alignItems = 'end';
      body.style.gap = '10px';
      if (L) L.style.gridArea = '';
      if (R) R.style.gridArea = '';
      if (center) center.style.gridArea = '';
    }
    resizePadHz();
  }

  function padOpen(on) {
    S.pad.on = !!on;
    PAD.classList.toggle('on', !!on);
    if (!on) {
      S.pad.yaw = S.pad.roll = S.pad.pitch = S.pad.rate = 0;
      document.querySelectorAll('.stick.act').forEach(el => el.classList.remove('act'));
      document.querySelectorAll('.stick .knob').forEach(k => {
        k.style.transform = 'translate(-50%,-50%)';
      });
    } else {
      padLayout();
      updatePadHud();
      // 自动打开时没有用户手势，浏览器会拒绝全屏；点「全屏」按钮才会真正生效
      if (isFullscreen()) { }
    }
  }
  $('padOpen').onclick = () => padOpen(true);
  $('pBack').onclick = () => padOpen(false);

  // ---- 全屏 / 退出（必须由用户手势触发，浏览器才允许）----
  function isFullscreen() {
    return !!(document.fullscreenElement || document.webkitFullscreenElement);
  }
  function enterFullscreen() {
    const el = document.documentElement;
    const req = el.requestFullscreen || el.webkitRequestFullscreen;
    if (!req) { toast('此浏览器不支持网页全屏，请手动横屏', true); return; }
    try {
      const r = req.call(el, { navigationUI: 'hide' });
      if (r && r.catch) r.catch(() => toast('全屏被浏览器拦截，请再点一次', true));
    } catch (e) {
      toast('此浏览器不支持网页全屏，请手动横屏', true);
    }
    try {
      if (screen.orientation && screen.orientation.lock) {
        screen.orientation.lock('landscape').catch(() => {
          toast('已全屏，但系统拒绝锁横屏，请手动旋转', true);
        });
      }
    } catch (e) {}
    setTimeout(padLayout, 250);
  }
  function exitFullscreen() {
    try {
      if (document.exitFullscreen) document.exitFullscreen();
      else if (document.webkitExitFullscreen) document.webkitExitFullscreen();
    } catch (e) {}
    try { if (screen.orientation && screen.orientation.unlock) screen.orientation.unlock(); } catch (e) {}
    setTimeout(padLayout, 250);
  }
  $('pFull').onclick = () => enterFullscreen();
  $('pExit').onclick = () => exitFullscreen();
  document.addEventListener('fullscreenchange', () => {
    $('pFull').classList.toggle('on', isFullscreen());
    setTimeout(padLayout, 120);
  });

  // 死区 + 曲线：中心 10% 忽略，剩余部分做 1.35 次幂，微调更细腻
  function padCurve(v) {
    const dz = 0.10, a = Math.abs(v);
    if (a < dz) return 0;
    return (v < 0 ? -1 : 1) * Math.pow((a - dz) / (1 - dz), 1.35);
  }

  function bindStick(el, onMove, onEnd) {
    const knob = el.querySelector('.knob');
    let pid = null, cx = 0, cy = 0, R = 1;
    const setK = (x, y) => {
      knob.style.transform =
        'translate(calc(-50% + ' + x.toFixed(1) + 'px), calc(-50% + ' + y.toFixed(1) + 'px))';
    };
    const apply = (e) => {
      let dx = e.clientX - cx, dy = e.clientY - cy;
      const d = Math.hypot(dx, dy) || 1;
      if (d > R) { dx = dx / d * R; dy = dy / d * R; }
      setK(dx, dy);
      onMove(padCurve(dx / R), padCurve(dy / R));
    };
    el.addEventListener('pointerdown', (e) => {
      e.preventDefault();
      pid = e.pointerId;
      try { el.setPointerCapture(pid); } catch (err) {}
      el.classList.add('act');
      const r = el.getBoundingClientRect();
      cx = r.left + r.width / 2;
      cy = r.top + r.height / 2;
      R = r.width / 2 - knob.offsetWidth / 2;
      apply(e);
    });
    el.addEventListener('pointermove', (e) => {
      if (pid !== null && e.pointerId === pid) apply(e);
    });
    const end = (e) => {
      if (pid !== null && e.pointerId !== undefined && e.pointerId !== pid) return;
      pid = null;
      el.classList.remove('act');
      setK(0, 0);
      onEnd();
    };
    el.addEventListener('pointerup', end);
    el.addEventListener('pointercancel', end);
    el.addEventListener('lostpointercapture', end);
  }

  bindStick($('stickL'),
    (x, y) => { S.pad.yaw = -x; S.pad.rate = -y; },
    () => { S.pad.yaw = 0; S.pad.rate = 0; });
  bindStick($('stickR'),
    (x, y) => { S.pad.roll = x; S.pad.pitch = y; },
    () => { S.pad.roll = 0; S.pad.pitch = 0; });

  // 兜底清零：pointerup 可能因手指滑出摇杆/切后台/来电等漏触发，
  // 一旦漏了，S.pad 会保持旧值，50Hz 持续发非零 C 包 → 固件一直让位、飞机继续飞。
  // 这里在窗口失焦/切后台/指针抬起时强制把所有摇杆量清 0。
  function forceReleaseSticks() {
    S.pad.yaw = 0; S.pad.rate = 0; S.pad.roll = 0; S.pad.pitch = 0;
    document.querySelectorAll('#stickL .knob, #stickR .knob').forEach(k => { k.style.transform = 'translate(-50%, -50%)'; });
    document.querySelectorAll('#stickL, #stickR').forEach(el => el.classList.remove('act'));
  }
  window.addEventListener('blur', forceReleaseSticks);
  document.addEventListener('visibilitychange', () => { if (document.hidden) forceReleaseSticks(); });
  // 注意：不要全局监听 pointerup 清零——双指同时操作左右摇杆时，一根抬起会连累另一根。
  // 单指抬起由各摇杆自身的 pointerup/pointercancel/lostpointercapture（bindStick 内）负责。

  // =====================================================================
  // 游戏手柄（Gamepad API）
  //   映射（启明星2 实测）：A=0 B=1 X=2 Y=3 Menu=9
  //   轴：0 左X 1 左Y 2 右X 3 右Y，向上/向左为负
  //   优先级：手柄 > 触屏遥控台 > 键盘（在 tick 内判定）
  // =====================================================================
  const GP_CAL_KEY = 'yaokun_gpad_cal_v1';

  // 从本地读回校准（中位/反转），换浏览器则重校准
  (function loadGpadCal() {
    try {
      const raw = localStorage.getItem(GP_CAL_KEY);
      if (!raw) return;
      const o = JSON.parse(raw);
      if (o && Array.isArray(o.cz) && Array.isArray(o.inv)) {
        S.gpad.cal.cz = o.cz.map(Number);
        S.gpad.cal.inv = o.inv.map(Boolean);
      }
    } catch (e) {}
  })();
  function saveGpadCal() {
    try { localStorage.setItem(GP_CAL_KEY, JSON.stringify(S.gpad.cal)); } catch (e) {}
  }

  // 轴处理：扣中位 → 死区 → 线性归一 → 可反转（线性，按用户要求不做曲线）
  const GP_DZ = 0.10;
  function gpAxis(i) {
    let v = S.gpad.prevAx[i] - S.gpad.cal.cz[i];
    if (!isFinite(v)) v = 0;
    if (Math.abs(v) > 1) v = (v > 0 ? 1 : -1);      // 脏数据钳制（曾出现 16.47）
    if (S.gpad.cal.inv[i]) v = -v;
    const a = Math.abs(v);
    if (a < GP_DZ) return 0;
    return (v < 0 ? -1 : 1) * ((a - GP_DZ) / (1 - GP_DZ)); // 线性重映射
  }

  // 找手柄：优先 standard 映射的设备，避免 index 变化导致选错
  function gpPick() {
    let pads = [];
    try { pads = [...navigator.getGamepads()].filter(Boolean); } catch (e) { pads = []; }
    if (!pads.length) return null;
    return pads.find(g => g.mapping === 'standard') || pads[0];
  }

  function setArmFromGpad(on) {
    S.armReq = !!on;
    const ab = $('armBtn');
    ab.textContent = S.armReq ? '已解锁（点击上锁）' : '长按解锁';
    ab.title = S.armReq ? '点一下上锁' : '按住 1 秒解锁';
    ab.classList.toggle('on', !!S.armReq);
  }

  function gpadArmStart() {
    if (S.armReq) { setArmFromGpad(false); send('C,0,0,0,0,0'); toast('已上锁（手柄A）'); return; }
    S.thr = 0; S.roll = S.pitch = S.yaw = 0; S.vzCmd = 0;   // 解锁前必须归零
    S.gpad.armHolding = true;
    S.gpad.armHoldT0 = performance.now();
    toast('保持A键解锁中…');
  }
  function gpadArmRelease() {
    if (S.gpad.armHolding) {
      S.gpad.armHolding = false;
      toast('松开过早，未解锁', true);
    }
  }

  // Y：缓降降落
  function startLanding() {
    if (!S.armReq) { toast('未解锁，无法降落指令', true); return; }
    S.landing = { active: true, t0: performance.now() };
    toast('缓降降落开始');
  }
  function landingStep(dt) {
    if (!S.armReq) { S.landing = null; return; }         // 已上锁/急停则结束
    const t = S.tele || {};
    const z = (typeof t.hvz === 'number') ? t.hvz : null;
    // 触地判定：高度 <8cm 且垂速很小 → 上锁
    if (z !== null && z < 0.08 && Math.abs(t.hvvz || 0) < 0.15) {
      setArmFromGpad(false);
      S.thr = 0; S.roll = S.pitch = S.yaw = 0; S.vzCmd = 0;
      send('C,0,0,0,0,0');
      S.landing = null;
      toast('已触地，自动上锁');
      return;
    }
    if (S.mode === 1) {
      S.vzCmd = -0.6;                                    // 定高：约 -0.21 m/s
      S.thr = clamp(S.thr, 0, 1);
    } else {
      S.vzCmd = 0;
      S.thr = clamp(S.thr - 0.20 * dt, 0, 1);            // 手动：渐变减油门
    }
  }

  // 手柄断连缓降兜底：不立即停桨
  function beginGpadFallback() {
    if (!S.armReq) return;
    S.gpadFallback = { active: true };
    toast('手柄断连 → 自动缓降', true);
  }
  function gpadFallbackStep(dt) {
    if (!S.armReq) { S.gpadFallback = null; return; }
    const t = S.tele || {};
    const z = (typeof t.hvz === 'number') ? t.hvz : null;
    if (z !== null && z < 0.08 && Math.abs(t.hvvz || 0) < 0.15) {
      setArmFromGpad(false);
      S.thr = 0; S.roll = S.pitch = S.yaw = 0; S.vzCmd = 0;
      send('C,0,0,0,0,0');
      S.gpadFallback = null;
      toast('已触地，自动上锁');
      return;
    }
    if (S.mode === 1) {
      S.vzCmd = -0.6;
    } else {
      S.vzCmd = 0;
      S.thr = clamp(S.thr - 0.20 * dt, 0, 1);            // 约 5 秒从满油门降到 0
    }
  }

  // 主轮询
  function gamepadPoll() {
    const gp = gpPick();
    const wasConn = S.gpad.connected;

    if (!gp) {
      if (wasConn) {                                     // 刚断开
        S.gpad.connected = false; S.gpad.ready = false;
        beginGpadFallback();
      }
      S.gpad.connected = false; S.gpad.ready = false;
      S.gpad.out.yaw = S.gpad.out.roll = S.gpad.out.pitch = S.gpad.out.rate = 0;
      renderGpadUI(null);
      return;
    }

    S.gpad.connected = true;
    S.gpad.index = gp.index;
    S.gpad.id = gp.id || '';

    // 原始轴（4 轴；不足补 0），存到 prevAx 供 gpAxis 使用
    for (let i = 0; i < 4; i++) {
      const v = gp.axes[i];
      S.gpad.prevAx[i] = isFinite(v) ? v : 0;
    }
    // 映射：左Y→油门速率（上为正），左X→偏航，右X→横滚，右Y→俯仰（下为正=抬头按原逻辑）
    const ly = gpAxis(1), lx = gpAxis(0), rx = gpAxis(2), ry = gpAxis(3);
    S.gpad.out.rate  = -ly;    // 上推(负)→正油门
    S.gpad.out.yaw   = -lx;    // 左推(负)→yaw 正(左转)
    S.gpad.out.roll  =  rx;    // 右推(正)→右倾
    S.gpad.out.pitch =  ry;    // 下推(正)→抬头(与原键盘方向键一致)
    S.gpad.ready = true;

    // A 长按解锁：按住超过 1s 且满足解锁前置（油门0/杆回中）
    if (S.gpad.armHolding) {
      const held = performance.now() - S.gpad.armHoldT0;
      if (held >= 1000 && !S.armReq) {
        S.gpad.armHolding = false;
        setArmFromGpad(true);
        toast('手柄解锁请求已发送');
      }
    }

    // 按键边沿检测
    const btns = gp.buttons || [];
    const pressed = (i) => !!(btns[i] && btns[i].pressed);
    const edge = (i) => pressed(i) && !S.gpad.btnPrev[i];
    const release = (i) => !pressed(i) && S.gpad.btnPrev[i];

    if (edge(0)) gpadArmStart();               // A
    if (release(0)) gpadArmRelease();
    if (edge(1)) { $('killBtn').click(); }     // B：急停（复用现有开关）
    if (edge(3)) startLanding();               // Y：缓降降落
    if (edge(2)) {                             // X：仅地面（未解锁）清油门
      if (!S.armReq) { S.thr = 0; toast('油门已归零（手柄X）'); }
      else toast('飞行中 X 无效，请用 B 急停或 Y 降落', true);
    }

    for (let i = 0; i < btns.length; i++) S.gpad.btnPrev[i] = pressed(i);

    renderGpadUI(gp);
  }

  // 手柄界面渲染（大图标高亮 + 轴值/进度条）
  function renderGpadUI(gp) {
    const dot = $('gpDot'), txt = $('gpTxt');
    if (!dot || !txt) return;
    if (!gp) {
      dot.className = 'dot bad'; txt.textContent = '未连接手柄';
      $('gpRaw').textContent = '未检测到手柄。请蓝牙连接后按任意键。';
    } else {
      dot.className = 'dot on'; txt.textContent = '已连接';
      const ax = gp.axes.map(a => (a >= 0 ? '+' : '') + a.toFixed(2)).join('  ');
      const bt = (gp.buttons || []).map((b, i) => b.pressed ? i : null).filter(x => x !== null).join(',') || '-';
      $('gpRaw').textContent = 'ID: ' + (gp.id || '?') + '\n映射: ' + (gp.mapping || '?') +
        '\n轴: ' + ax + '\n按下键号: ' + bt;
    }
    const pr = (i) => !!(gp && gp.buttons && gp.buttons[i] && gp.buttons[i].pressed);
    // 手柄热区高亮 + 右侧按键卡高亮
    toggleGpKey('gpA', pr(0)); toggleGpKey('kA', pr(0));
    toggleGpKey('gpB', pr(1)); toggleGpKey('kB', pr(1));
    toggleGpKey('gpX', pr(2)); toggleGpKey('kX', pr(2));
    toggleGpKey('gpY', pr(3)); toggleGpKey('kY', pr(3));
    toggleGpKey('gpMenu', pr(9));
    toggleGpKey('gpView', pr(8));
    toggleGpKey('gpGuide', pr(16));
    toggleGpKey('gpDpad', pr(12) || pr(13) || pr(14) || pr(15));
    // 摇杆数值 + 进度条（用处理后的映射值，观感更贴近控制量）
    const lx = gp ? S.gpad.out.yaw : 0, ly = gp ? S.gpad.out.rate : 0;
    const rx = gp ? S.gpad.out.roll : 0, ry = gp ? S.gpad.out.pitch : 0;
    setAxis('axLy', 'barLy', ly); setAxis('axLx', 'barLx', lx);
    setAxis('axRx', 'barRx', rx); setAxis('axRy', 'barRy', ry);
    // 圆点按原始轴位置（直观反映摇杆物理位置）
    moveGpKnob('gpKnobL', gp ? clamp(S.gpad.prevAx[0], -1, 1) : 0, gp ? clamp(S.gpad.prevAx[1], -1, 1) : 0);
    moveGpKnob('gpKnobR', gp ? clamp(S.gpad.prevAx[2], -1, 1) : 0, gp ? clamp(S.gpad.prevAx[3], -1, 1) : 0);
  }
  function toggleGpKey(id, on) { const el = $(id); if (el) el.classList.toggle('on', !!on); }
  function setAxis(vId, bId, v) {
    const t = $(vId), b = $(bId); if (!t || !b) return;
    t.textContent = (v >= 0 ? '+' : '') + v.toFixed(2);
    const w = Math.abs(v) * 50;
    b.style.width = w + '%';
    b.style.left = v >= 0 ? '50%' : (50 - w) + '%';
  }
  function moveGpKnob(id, x, y) {
    const el = $(id); if (!el) return;
    const cx = parseFloat(el.dataset.cx) || 0, cy = parseFloat(el.dataset.cy) || 0;
    el.setAttribute('transform', 'translate(' + (cx + x * 26).toFixed(1) + ',' + (cy + y * 26).toFixed(1) + ')');
  }

  // 手柄页开关（独立页面，hash 同步，可单独打开/收藏）
  function gpPageOpen(on) {
    const p = $('gpPage');
    p.classList.toggle('show', !!on);
    if (on) { try { location.hash = 'pad'; } catch (e) {} }
    else if (location.hash === '#pad') { try { history.replaceState(null, '', location.pathname + location.search); } catch (e) {} }
  }
  $('gpOpen').onclick = () => {
    gpPageOpen(true); gamepadPoll();
    setTimeout(() => {   // 等布局完成再量尺寸
      resizeGpAtt();
      const t = S.tele || {};
      drawAttitudeOn(gpCvs, gpCtx, t.roll || 0, t.pitch || 0, yawToHeading(t.yaw || 0));
    }, 60);
  };
  $('gpBack').onclick = () => gpPageOpen(false);
  if (location.hash === '#pad') gpPageOpen(true);
  window.addEventListener('hashchange', () => gpPageOpen(location.hash === '#pad'));

  setInterval(gamepadPoll, 16);   // ~60Hz

  // 校准按钮：记录当前所有轴为零点（把摇杆回中再点）
  $('gpCalBtn').onclick = () => {
    const gp = gpPick();
    if (!gp) { toast('先连接手柄再校准', true); return; }
    for (let i = 0; i < 4; i++) S.gpad.cal.cz[i] = isFinite(gp.axes[i]) ? gp.axes[i] : 0;
    saveGpadCal();
    toast('中位已校准');
  };
  // 方向反转：依次切换 左Y→右Y→左X→右X
  let gpInvIdx = 1;
  $('gpInvBtn').onclick = () => {
    S.gpad.cal.inv[gpInvIdx] = !S.gpad.cal.inv[gpInvIdx];
    saveGpadCal();
    const names = ['左X(偏航)', '左Y(油门)', '右X(横滚)', '右Y(俯仰)'];
    toast(names[gpInvIdx] + (S.gpad.cal.inv[gpInvIdx] ? ' 已反转' : ' 已恢复') + '（再点切换下一个）');
    gpInvIdx = (gpInvIdx + 1) % 4;
  };
  $('gpCalReset').onclick = () => {
    S.gpad.cal.cz = [0, 0, 0, 0];
    S.gpad.cal.inv = [false, false, false, false];
    saveGpadCal();
    toast('校准已重置');
  };


  // 解锁改成"点击"：手机上长按容易被系统的长按菜单/选中打断。
  // 点击后由 50Hz 的 C 包持续带上 arm=1，固件需要连续 800ms 才真正解锁。
  $('pArm').onclick = () => {
    if (S.armReq) {
      S.armReq = false;
      send('C,0,0,0,0,0');
      toast('已上锁');
    } else {
      // 解锁前必须油门归零、杆回中，否则固件会拒绝，表现为"点了没反应"
      S.thr = 0; S.roll = 0; S.pitch = 0; S.yaw = 0; S.vzCmd = 0;
      S.pad.rate = 0;
      S.armReq = true;
      toast('解锁请求已发送，约 1 秒后生效');
    }
    updatePadHud();
  };
  $('pKill').onclick = () => $('killBtn').click();
  $('pUnkill').onclick = () => $('clearKillBtn').click();   // 复用桌面"解除急停锁"（含 confirm）
  $('pAltBtn').onclick = () => requestMode(S.mode === 1 ? 0 : 1);
  $('pTko').onclick = () => requestMode(2);
  $('pPosBtn').onclick = () => $('posBtn').click();

  // ---- 精简 HUD（10Hz 刷新足够，避免与 500Hz 控制抢资源）----
  function updatePadHud() {
    const t = S.tele || {};
    const z = (typeof t.hvz === 'number') ? t.hvz : 0;
    const vz = (typeof t.hvvz === 'number') ? t.hvvz : 0;
    const thr = (typeof t.hvthr === 'number') ? t.hvthr : S.thr;

    $('pAlt').textContent = z.toFixed(2);
    $('pAlt2').textContent = z.toFixed(2);
    $('pVz').textContent = (vz >= 0 ? '+' : '') + vz.toFixed(2);
    $('pThr').textContent = Math.round(thr * 100);
    $('pMode').textContent = (MODE_NAMES[S.mode] || '手动');
    $('pBatt').textContent = (typeof t.vbatt === 'number') ? t.vbatt.toFixed(2) : '--';

    const locked = !!(t.posst === 2);
    const pc = $('pPosChip');
    pc.textContent = '定点 ' + (S.posOn ? (locked ? '锁定' : '待命') : '关');
    pc.className = 'pchip ' + (S.posOn ? (locked ? 'ok' : '') : 'warn');

    const lk = $('pLinkChip');
    lk.textContent = S.connected
      ? ('链路 ' + (S.latency != null ? Math.round(S.latency) + 'ms' : 'OK'))
      : '未连接';
    lk.className = 'pchip ' + (S.connected ? 'ok' : 'bad');

    $('pBattChip').className = 'pchip ' +
      ((typeof t.vbatt === 'number' && t.vbatt < 3.5) ? 'warn' : '');

    const ab = $('pArm');
    ab.textContent = S.armReq ? '已解锁' : '长按解锁';
    ab.title = S.armReq ? '点一下上锁' : '按住 1 秒解锁';
    ab.classList.toggle('on', !!S.armReq);
    $('pAltBtn').classList.toggle('on', S.mode === 1);
    $('pPosBtn').classList.toggle('on', !!S.posOn);

    const mot = $('pMot').children;
    for (let i = 0; i < 4; i++) {
      const v = (typeof t['m' + i] === 'number') ? t['m' + i] : 0;
      mot[i].style.setProperty('--h', (clamp(v, 0, 1) * 100).toFixed(0) + '%');
    }
  }

  // ---- 姿态球（精简地平仪）----
  const phz = $('phz');
  const phzCtx = phz.getContext('2d');
  let phzW = 0, phzH = 0;

  function resizePadHz() {
    const dpr = window.devicePixelRatio || 1;
    const w = phz.clientWidth || 160, h = phz.clientHeight || 160;
    phzW = w; phzH = h;
    phz.width = Math.round(w * dpr);
    phz.height = Math.round(h * dpr);
    phzCtx.setTransform(dpr, 0, 0, dpr, 0, 0);
  }

  function drawPadHz() {
    const t = S.tele || {};
    const roll = (t.roll || 0), pitch = (t.pitch || 0);
    const w = phzW || 160, h = phzH || 160;
    const cx = w / 2, cy = h / 2, R = Math.min(w, h) / 2 - 1;
    if (R <= 2) return;
    const ctx = phzCtx;

    ctx.clearRect(0, 0, w, h);
    ctx.save();
    ctx.beginPath(); ctx.arc(cx, cy, R, 0, Math.PI * 2); ctx.clip();
    ctx.translate(cx, cy);
    ctx.rotate(roll * Math.PI / 180);
    const py = clamp(pitch, -45, 45) * (R / 45);

    ctx.fillStyle = '#123a52';
    ctx.fillRect(-R * 2, -R * 2, R * 4, R * 2 + py);
    ctx.fillStyle = '#2a1d12';
    ctx.fillRect(-R * 2, py, R * 4, R * 2);

    ctx.strokeStyle = 'rgba(56,189,248,.85)';
    ctx.lineWidth = 2;
    ctx.beginPath(); ctx.moveTo(-R, py); ctx.lineTo(R, py); ctx.stroke();

    ctx.strokeStyle = 'rgba(230,237,246,.30)';
    ctx.lineWidth = 1;
    for (let d = -30; d <= 30; d += 10) {
      if (d === 0) continue;
      const y = py - d * (R / 45);
      const half = R * ((d % 20 === 0) ? 0.42 : 0.26);
      ctx.beginPath(); ctx.moveTo(-half, y); ctx.lineTo(half, y); ctx.stroke();
    }
    ctx.restore();

    ctx.strokeStyle = '#e6edf6';
    ctx.lineWidth = 2;
    ctx.beginPath();
    ctx.moveTo(cx - R * 0.36, cy); ctx.lineTo(cx - R * 0.12, cy);
    ctx.moveTo(cx + R * 0.12, cy); ctx.lineTo(cx + R * 0.36, cy);
    ctx.moveTo(cx, cy - 4); ctx.lineTo(cx, cy + 4);
    ctx.stroke();

    ctx.strokeStyle = '#1e2836';
    ctx.lineWidth = 1;
    ctx.beginPath(); ctx.arc(cx, cy, R, 0, Math.PI * 2); ctx.stroke();
  }

  (function padLoop() {
    if (S.pad.on) drawPadHz();
    requestAnimationFrame(padLoop);
  })();
  setInterval(() => { if (S.pad.on) updatePadHud(); }, 100);
  window.addEventListener('resize', () => { if (S.pad.on) padLayout(); });
  window.addEventListener('orientationchange', () => { if (S.pad.on) setTimeout(padLayout, 120); });

  // 手机横屏进入页面时自动展开遥控台（桌面端不触发）；加 ?pad=1 可强制打开
  // 触屏设备一律直接进遥控台（不再要求横屏），竖屏自动走竖屏排布；
  if (new URLSearchParams(location.search).has('pad') ||
      matchMedia('(pointer: coarse)').matches) {
    padOpen(true);
  }

})();
</script>
</body>
</html>

)HVAPPHTML";

#endif // HV_WEB_APP_H_
