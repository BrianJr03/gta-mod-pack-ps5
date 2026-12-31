// The strict ES5 check of web/build.sh: ES2015+ syntax fails with a line and column, and the real page passes.
const assert = require("assert"), fs = require("fs"), path = require("path");
const web = path.join(__dirname, "../web");
const { check, checkHtml } = require(path.join(web, "es5.cjs"));

const bad = ["let x = 1;", "var f = () => 1;", "var s = `t`;", "class A {}", "var o = { a() {} };", "var { a } = {};", "function f(a = 1) {}", "for (var x of []) {}"];
for (const code of bad) {
	new Function(code); // what build.sh relied on before: it accepts all of these
	assert.throws(() => check("var ok = 1;\n" + code, "t"), /^not ES5: t line 2, column \d+: /, code);
}
assert.throws(() => checkHtml("<p>\n<script>\nvar a;\nlet b;\n</script>", "h"), /^not ES5: h line 4, /);
checkHtml("<script>\n@SCRIPT@\n</script>", "h"); // the slot for page.js is checked separately

const html = fs.readFileSync(path.join(web, "page.html"), "utf8");
const scripts = [...html.matchAll(/<script>([\s\S]*?)<\/script>/g)].map(m => m[1]);
assert.strictEqual(scripts.length, 2);
scripts.forEach((s, i) => check(s, "page.html script " + (i + 1)));
console.log("test_es5: " + bad.length + " ES2015 snippets refused, page.html scripts pass. all ok");
