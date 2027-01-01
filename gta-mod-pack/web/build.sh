#!/bin/bash
# page.in.html + page.js -> page.html.  Needs TypeScript and acorn (npm install typescript@5 acorn@8); $1: the folder with node_modules.
# Comments and indentation are left out of page.html: it is sent whole on every load and must stay under 64 KB.
set -e; cd "$(dirname "$0")"
NODE_PATH="$1/node_modules" node -e '
const ts=require("typescript"),fs=require("fs"),es5=require("./es5.cjs");
const js=ts.transpileModule(fs.readFileSync("page.js","utf8"),{compilerOptions:{target:ts.ScriptTarget.ES5,removeComments:true,downlevelIteration:false}}).outputText.replace(/^[ \t]+/gm,"");
if(/<\/script/i.test(js))throw "script end";
new Function(js);
es5.check(js,"page.js (ES5 output)");
const html=fs.readFileSync("page.in.html","utf8");
es5.checkHtml(html,"page.in.html");
fs.writeFileSync("page.html",html.replace("@SCRIPT@",()=>js));'
