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
</style>
</head>
<body>
<div class="app">
  <header>
    <div class="brand"><div class="logo">✦</div><div>悬停控制台<div class="sub">YaoKun Drone · Hover V2</div></div></div>
    <div class="spacer"></div>
    <button id="padOpen" class="pill" title="手机横屏虚拟摇杆"
            style="cursor:pointer;border-color:rgba(56,189,248,.55);color:var(--accent)">遥控台</button>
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

<div class="overlay" id="overlay">
  <div class="box">
    <h3>未连接飞控</h3>
    <p>请先连接无人机热点 YaoKun_Drone，然后点击重新连接。</p>
    <button class="primary" id="reconnect">重新连接</button>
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
    sm: {}                  // 显示层平滑缓存（仅影响观感，不影响固件控制）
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

  function drawAttitude(rollDeg, pitchDeg, hdgDeg) {
    const r = cvs.getBoundingClientRect();
    const w = r.width, h = r.height;
    if (w < 10 || h < 10) return;
    const cx = w / 2, cy = h / 2;
    const R = Math.min(w, h) * 0.42;

    ctx.clearRect(0, 0, w, h);

    // 背景网格
    ctx.save();
    ctx.beginPath();
    ctx.arc(cx, cy, R, 0, Math.PI * 2);
    ctx.clip();

    ctx.translate(cx, cy);
    // 滚转：固件约定 roll>0 = 右倾。右倾时天空向左移、地平线呈"/"（左低右高），
    // 在 canvas（y 向下）里就是顺时针 → 正角度。（2026-12-08 修正：原来多了负号，方向反了）
    ctx.rotate(rollDeg * Math.PI / 180);
    const pitchPx = clamp(pitchDeg, -90, 90) * (R / 45);
    ctx.translate(0, pitchPx);

    // 天空
    const sky = ctx.createLinearGradient(0, -R * 2, 0, 0);
    sky.addColorStop(0, '#0e2a44');
    sky.addColorStop(1, '#1d4f74');
    ctx.fillStyle = sky;
    ctx.fillRect(-R * 2, -R * 2, R * 4, R * 2);

    // 地面
    const gnd = ctx.createLinearGradient(0, 0, 0, R * 2);
    gnd.addColorStop(0, '#3b2a12');
    gnd.addColorStop(1, '#181209');
    ctx.fillStyle = gnd;
    ctx.fillRect(-R * 2, 0, R * 4, R * 2);

    // 地平线
    ctx.strokeStyle = '#e2e8f0';
    ctx.lineWidth = 2;
    ctx.beginPath();
    ctx.moveTo(-R * 2, 0);
    ctx.lineTo(R * 2, 0);
    ctx.stroke();

    // 俯仰刻度
    ctx.strokeStyle = 'rgba(226,232,240,.55)';
    ctx.fillStyle = 'rgba(226,232,240,.75)';
    ctx.lineWidth = 1;
    ctx.font = '10px ui-monospace, monospace';
    ctx.textAlign = 'center';
    for (let d = -40; d <= 40; d += 10) {
      if (d === 0) continue;
      const y = -d * (R / 45);
      const half = (d % 20 === 0) ? R * 0.42 : R * 0.24;
      ctx.beginPath();
      ctx.moveTo(-half, y);
      ctx.lineTo(half, y);
      ctx.stroke();
      if (d % 20 === 0) ctx.fillText(Math.abs(d), 0, y - 3);
    }
    ctx.restore();

    // 外圈
    ctx.beginPath();
    ctx.arc(cx, cy, R, 0, Math.PI * 2);
    ctx.strokeStyle = '#1e2836';
    ctx.lineWidth = 8;
    ctx.stroke();
    ctx.beginPath();
    ctx.arc(cx, cy, R, 0, Math.PI * 2);
    ctx.strokeStyle = '#2a3a4e';
    ctx.lineWidth = 1;
    ctx.stroke();

    // 固定机标
    ctx.strokeStyle = '#fbbf24';
    ctx.lineWidth = 2.5;
    ctx.beginPath();
    ctx.moveTo(cx - R * 0.42, cy);
    ctx.lineTo(cx - R * 0.12, cy);
    ctx.moveTo(cx + R * 0.12, cy);
    ctx.lineTo(cx + R * 0.42, cy);
    ctx.stroke();
    ctx.beginPath();
    ctx.arc(cx, cy, 3, 0, Math.PI * 2);
    ctx.fillStyle = '#fbbf24';
    ctx.fill();

    // 顶部航向
    ctx.fillStyle = '#7d8da3';
    ctx.font = '11px ui-monospace, monospace';
    ctx.textAlign = 'center';
    const hdgNow = (typeof hdgDeg === 'number')
      ? hdgDeg
      : yawToHeading((S.tele && S.tele.yaw) ? S.tele.yaw : 0);
    ctx.fillText('机头 ' + String(Math.round(hdgNow)).padStart(3, '0') + '°', cx, cy - R - 6);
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
  const THR_RATE = 0.55;      // 油门/秒
  const THR_RATE_FINE = 0.18;

  function tick() {
    const now = performance.now();
    const dt = clamp((now - S.lastTick) / 1000, 0, 0.1);
    S.lastTick = now;

    const keys = S.keys;
    const fine = S.fine ? 0.4 : 1.0;

    // 方向输入（与固件语义对齐：yaw>0 左转，pitch>0 抬头，roll>0 右倾）
    // 遥控台开启时走模拟量，否则走键盘
    const padOn = !!(S.pad && S.pad.on);
    let yaw = padOn ? S.pad.yaw
            : (keys.has('KeyA') ? 1 : 0) - (keys.has('KeyD') ? 1 : 0);
    let roll = padOn ? S.pad.roll
            : (keys.has('ArrowRight') ? 1 : 0) - (keys.has('ArrowLeft') ? 1 : 0);
    let pitch = padOn ? S.pad.pitch
            : (keys.has('ArrowDown') ? 1 : 0) - (keys.has('ArrowUp') ? 1 : 0);

    // 定高模式下方向量降权，避免"一按就冲出去"
    if (S.mode === 1) {
      roll = roll * 0.7; pitch = pitch * 0.7;
    }
    S.roll = roll; S.pitch = pitch; S.yaw = yaw;

    if (padOn) {
      // 纵轴是"油门速率"而不是绝对位置：手指离开就停住，不会掉高也不会窜高
      if (S.mode === 1) {
        S.vzCmd = clamp(S.pad.rate, -1, 1) * 0.8;
      } else {
        S.vzCmd = 0;
        const rate = (S.fine ? THR_RATE_FINE : THR_RATE) * dt;
        S.thr = clamp(S.thr + S.pad.rate * rate, 0, 1);
      }
    } else {
      // W/S：手动模式调油门；定高模式给目标垂直速度
      const up = keys.has('KeyW') ? 1 : 0;
      const down = keys.has('KeyS') ? 1 : 0;
      const dir = up - down;
      if (S.mode === 1) {
        S.vzCmd = dir * 0.8;
      } else {
        S.vzCmd = 0;
        if (dir !== 0) {
          const rate = (S.fine ? THR_RATE_FINE : THR_RATE) * dt;
          S.thr = clamp(S.thr + dir * rate, 0, 1);
        }
      }
    }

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
