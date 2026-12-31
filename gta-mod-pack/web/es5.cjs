// Strict ES5 parse for the scripts in page.html: the PS5 browser can't run ES2015+ syntax, and new Function accepts it.
let acorn;
try { acorn = require("acorn"); } catch (e) {
	throw "acorn is missing. Install it next to typescript: cd <dir> && npm i acorn@8, then run web/build.sh <dir> again";
}

// Throws "<name> line L, column C: <message>" plus the offending line when code is not ES5. firstLine numbers the lines of code.
function check(code, name, firstLine = 1) {
	try {
		acorn.parse(code, { ecmaVersion: 5, sourceType: "script", locations: true });
	} catch (e) {
		if (!e.loc) throw e;
		const text = code.split("\n")[e.loc.line - 1] || "";
		const at = Math.max(0, e.loc.column - 40);
		throw `not ES5: ${name} line ${e.loc.line + firstLine - 1}, column ${e.loc.column + 1}: ${e.message.replace(/ \(\d+:\d+\)$/, "")}\n  ${text.slice(at, at + 80)}\n  ${" ".repeat(e.loc.column - at)}^`;
	}
}

// Checks every inline <script> of an HTML template except the @SCRIPT@ slot, numbering lines as in the file.
function checkHtml(html, name) {
	const re = /<script>([\s\S]*?)<\/script>/g;
	let m;
	while ((m = re.exec(html))) {
		if (m[1].includes("@SCRIPT@")) continue;
		check(m[1], name, html.slice(0, m.index).split("\n").length);
	}
}

module.exports = { check, checkHtml };
