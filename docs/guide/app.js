"use strict";
const byId = (id) => document.getElementById(id);

function el(tag, props = {}, ...children) {
    const node = Object.assign(document.createElement(tag), props);
    node.append(...children.filter((child) => child !== null && child !== undefined));
    return node;
}

function facts(pairs) {
    const list = el("dl");
    for (const [name, value] of pairs) {
        if (value) {
            list.append(el("dt", { textContent: name }), el("dd", { textContent: value }));
        }
    }
    return list;
}

function show() {
    const [wanted, ...rest] = location.hash.slice(1).split("/");
    const sections = [...document.querySelectorAll("main > section")];
    const current = sections.some((section) => section.id === wanted) ? wanted : "start";
    for (const section of sections) {
        section.hidden = section.id !== current;
    }
    for (const link of byId("nav").children) {
        link.toggleAttribute("aria-current", link.hash === "#" + current);
    }
    if (current === "docs") {
        openDoc(rest.join("/"));
    }
    window.scrollTo(0, 0);
}

const SYSTEMS = ["renderer", "world", "audio", "assets"];
const CORE = ["base", "math", "platform"];

function layerOf(name) {
    if (name.startsWith("game")) {
        return "game";
    }
    if (name.startsWith("tooling")) {
        return "tooling";
    }
    if (name.includes("raylib") || name === "shaders") {
        return "adapter";
    }
    if (SYSTEMS.includes(name)) {
        return "systems";
    }
    if (CORE.includes(name)) {
        return "core";
    }
    return name === "runtime" ? "runtime" : "application";
}

function layerOfPath(path) {
    const found = [["games", "game"], ["source/runtime", "runtime"], ["source/engine/application", "application"], ["source/engine/systems", "systems"], ["source/engine/core", "core"], ["source/adapters", "adapter"], ["source/shaders", "adapter"], ["source/tooling", "tooling"], ["tools", "tooling"], ["cmake", "tooling"]].find(([start]) => path === start || path.startsWith(start + "/"));
    return found ? "L-" + found[1] : "";
}

function layers() {
    const box = (layer, name, what) => el("div", { className: "box L-" + layer }, el("b", { textContent: name }), what);
    const rows = [["game", "Game: games/jetFighter", "rules, looks, sounds, key bindings"], ["runtime", "Runtime: source/runtime", "settings, window, splash, then starts the engine"], ["application", "Engine: application layer", "the frame loop and what a game may call"], ["systems", "Engine: systems layer", "renderer, audio, world, assets"], ["core", "Engine: core layer", "platform, math, base"]];
    const stack = el("div", { className: "stack" });
    rows.forEach(([layer, name, what], index) => {
        stack.append(box(layer, name, what));
        if (index < rows.length - 1) {
            stack.append(el("div", { className: "arrow", textContent: "\u2193" }));
        }
    });
    stack.append(el("div", { className: "side" }, box("adapter", "Adapter: source/adapters/raylib", "window, renderer and audio, written with raylib (vendor/)")));
    byId("layers").append(stack);
}

function diagrams(list) {
    for (const [index, diagram] of list.entries()) {
        const image = el("img", { src: "diagrams/" + diagram.file, alt: diagram.title, width: diagram.width, loading: "lazy" });
        const button = el("button", { type: "button", className: "picture", title: "Fit or full size", onclick: () => button.classList.toggle("full") }, image);
        byId("diagram-list").append(el("details", { open: index === 0 }, el("summary", { textContent: diagram.title }), button));
    }
}

let library = [];

function inline(text) {
    const out = [];
    const marks = /`([^`]+)`|!?\[([^\]]*)\]\(([^)\s]+)\)|\*\*([^*]+)\*\*|<(https?:[^>]+)>/g;
    let last = 0;
    for (const match of text.matchAll(marks)) {
        out.push(text.slice(last, match.index));
        const [whole, code, label, target, bold, bare] = match;
        if (code !== undefined) {
            out.push(el("code", { textContent: code }));
        } else if (bold !== undefined) {
            out.push(el("strong", {}, ...inline(bold)));
        } else if (bare !== undefined) {
            out.push(el("a", { href: bare, textContent: bare, rel: "noreferrer", target: "_blank" }));
        } else {
            out.push(link(label, target, whole.startsWith("!")));
        }
        last = match.index + whole.length;
    }
    out.push(text.slice(last));
    return out;
}

let folder = "";

function link(label, target, isPicture) {
    if (/^https?:/.test(target)) {
        return el("a", { href: target, rel: "noreferrer", target: "_blank" }, ...inline(label));
    }
    const path = new URL(target, "http://repo/" + folder).pathname.slice(1);
    const picture = /^docs\/diagrams\/([\w-]+\.svg)$/.exec(path);
    if (isPicture && picture) {
        const button = el("button", { type: "button", className: "picture", onclick: () => button.classList.toggle("full") }, el("img", { src: "diagrams/" + picture[1], alt: label }));
        return button;
    }
    if (library.some((doc) => doc.path === path)) {
        return el("a", { href: "#docs/" + path }, ...inline(label));
    }
    return el("span", {}, ...inline(label));
}

function markdown(text) {
    const lines = text.replace(/<!--[\s\S]*?-->/g, "").split("\n");
    const out = [];
    let index = 0;
    const cells = (line) => line.trim().replace(/^\||\|$/g, "").split(/(?<!\\)\|/).map((cell) => cell.trim().replaceAll("\\|", "|"));
    const item = /^(\s*)([-*]|\d+\.)\s+(.*)$/;
    const starts = (line) => /^\s*(#{1,6}\s|```|\||>)/.test(line) || item.test(line);
    while (index < lines.length) {
        const line = lines[index];
        const fence = /^(\s*)```/.exec(line);
        const heading = /^(#{1,6})\s+(.*)$/.exec(line);
        if (!line.trim()) {
            index += 1;
        } else if (fence) {
            const code = [];
            for (index += 1; index < lines.length && !/^\s*```/.test(lines[index]); index += 1) {
                code.push(lines[index].slice(fence[1].length));
            }
            index += 1;
            out.push(el("pre", {}, el("code", { textContent: code.join("\n") })));
        } else if (heading) {
            out.push(el("h" + Math.min(heading[1].length + 1, 4), {}, ...inline(heading[2])));
            index += 1;
        } else if (line.trim().startsWith("|")) {
            const rows = [];
            for (; index < lines.length && lines[index].trim().startsWith("|"); index += 1) {
                rows.push(cells(lines[index]));
            }
            const [head, , ...body] = rows;
            out.push(el("div", { className: "table" }, el("table", {}, el("thead", {}, el("tr", {}, ...head.map((cell) => el("th", {}, ...inline(cell))))), el("tbody", {}, ...body.map((row) => el("tr", {}, ...row.map((cell) => el("td", {}, ...inline(cell)))))))));
        } else if (item.test(line)) {
            const [, indent, mark, first] = item.exec(line);
            const list = el(/\d/.test(mark) ? "ol" : "ul");
            if (/\d/.test(mark)) {
                list.start = parseInt(mark, 10);
            }
            let next = [null, indent, mark, first];
            while (next && next[1].length === indent.length) {
                const body = [];
                for (index += 1; index < lines.length; index += 1) {
                    const inside = lines[index].length - lines[index].trimStart().length;
                    if (lines[index].trim() ? inside <= indent.length : !(lines[index + 1] || "").startsWith(indent + " ")) {
                        break;
                    }
                    body.push(lines[index].slice(indent.length + 2));
                }
                let more = 0;
                while (more < body.length && body[more].trim() && !starts(body[more])) {
                    more += 1;
                }
                list.append(el("li", {}, ...inline([next[3], ...body.slice(0, more).map((part) => part.trim())].join(" ")), ...markdown(body.slice(more).join("\n"))));
                next = item.exec(lines[index] || "");
            }
            out.push(list);
        } else if (line.startsWith(">")) {
            const quoted = [];
            for (; index < lines.length && lines[index].startsWith(">"); index += 1) {
                quoted.push(lines[index].replace(/^>\s?/, ""));
            }
            out.push(el("blockquote", {}, ...markdown(quoted.join("\n"))));
        } else {
            const words = [line.trim()];
            for (index += 1; index < lines.length && lines[index].trim() && !starts(lines[index]); index += 1) {
                words.push(lines[index].trim());
            }
            out.push(el("p", {}, ...inline(words.join(" "))));
        }
    }
    return out;
}

function docList() {
    let group = "";
    for (const doc of library) {
        const at = doc.path.split("/").slice(0, -1).join("/") || "repository";
        if (at !== group) {
            group = at;
            byId("doc-list").append(el("h4", { textContent: at }));
        }
        byId("doc-list").append(el("a", { href: "#docs/" + doc.path, textContent: doc.title }));
    }
}

function openDoc(path) {
    const doc = library.find((one) => one.path === path) || library.find((one) => one.path === "docs/design/start-here.md") || library[0];
    if (!doc) {
        return;
    }
    folder = doc.path.slice(0, doc.path.lastIndexOf("/") + 1);
    byId("doc").replaceChildren(el("p", { className: "path", textContent: doc.path }), ...markdown(doc.text));
    for (const one of byId("doc-list").querySelectorAll("a")) {
        one.toggleAttribute("aria-current", one.getAttribute("href") === "#docs/" + doc.path);
    }
}

function modules(all) {
    const names = Object.keys(all);
    const picker = el("div", { className: "picker" });
    const out = el("div", { className: "card" });
    const choose = (name) => {
        for (const button of picker.children) {
            button.setAttribute("aria-pressed", button.textContent === name);
        }
        const users = names.filter((other) => (all[other].depends || []).includes(name));
        out.replaceChildren(el("h3", {}, el("span", { className: "tag L-" + layerOf(name), textContent: layerOf(name) }), name), facts([["Uses", (all[name].depends || []).join(", ") || "nothing"], ["Used by", users.join(", ") || "nothing"]]));
    };
    for (const name of names) {
        picker.append(el("button", { type: "button", className: "L-" + layerOf(name), textContent: name, onclick: () => choose(name) }));
    }
    byId("depends").append(picker, out);
    choose(names.includes("application") ? "application" : names[0]);
    for (const name of names) {
        const module = all[name];
        byId("module-list").append(el("article", { className: "card L-" + layerOf(name) }, el("h2", { textContent: name }), el("p", { className: "path", textContent: module.folder }), facts([["What", module.what], ["Why", module.why], ["Impact", module.impact], ["Uses", (module.depends || []).join(", ")]])));
    }
}

function flows(list) {
    const picker = byId("flow-picker");
    const choose = (flow) => {
        for (const button of picker.children) {
            button.setAttribute("aria-pressed", button.textContent === flow.title);
        }
        const steps = el("ol", { className: "steps" });
        for (const step of flow.steps) {
            steps.append(el("li", { className: "L-" + step.layer }, el("span", { className: "tag", textContent: step.layer }), el("code", { textContent: step.call }), el("p", { className: "path", textContent: step.file + ":" + step.line }), el("p", { textContent: step.what }), el("p", { className: "why", textContent: "Why: " + step.why })));
        }
        byId("flow").replaceChildren(el("h2", { textContent: flow.question }), steps);
    };
    for (const flow of list) {
        picker.append(el("button", { type: "button", textContent: flow.title, onclick: () => choose(flow) }));
    }
    choose(list[0]);
}

function tree(folders, files, query) {
    const root = { folders: new Map(), files: [] };
    const words = query.toLowerCase();
    for (const [path, file] of Object.entries(files)) {
        if (words && !(path + " " + file.does + " " + file.why).toLowerCase().includes(words)) {
            continue;
        }
        const parts = path.split("/");
        const name = parts.pop();
        let node = root;
        for (const part of parts) {
            if (!node.folders.has(part)) {
                node.folders.set(part, { folders: new Map(), files: [] });
            }
            node = node.folders.get(part);
        }
        node.files.push([name, file]);
    }
    const draw = (node, prefix) => {
        const out = [];
        for (const [name, child] of [...node.folders].sort()) {
            const path = prefix + name;
            const about = folders[path];
            out.push(el("details", { open: Boolean(words) }, el("summary", { className: layerOfPath(path), textContent: name + "/" }), el("div", { className: "entry" }, about ? facts([["Why", about.why], ["Impact", about.impact]]) : null), ...draw(child, path + "/")));
        }
        for (const [name, file] of node.files.sort()) {
            out.push(el("details", {}, el("summary", { textContent: name }), el("div", { className: "entry" }, facts([["Does", file.does], ["Why", file.why]]))));
        }
        return out;
    };
    const drawn = draw(root, "");
    byId("tree").replaceChildren(...(drawn.length ? drawn : [el("p", { textContent: "Nothing matches. Try a shorter word." })]));
}

function classes(groups, query) {
    const words = query.toLowerCase();
    const out = [];
    for (const [module, types] of Object.entries(groups)) {
        const rows = Object.entries(types).filter(([name, [why, does]]) => !words || (name + " " + why + " " + does + " " + module).toLowerCase().includes(words));
        if (rows.length) {
            out.push(el("h2", {}, el("span", { className: "tag L-" + layerOf(module), textContent: layerOf(module) }), module), ...rows.map(([name, [why, does]]) => el("article", { className: "card L-" + layerOf(module) }, el("h3", { textContent: name }), facts([["Why", why], ["Does", does]]))));
        }
    }
    byId("class-list").replaceChildren(...(out.length ? out : [el("p", { textContent: "Nothing matches. Try a shorter word." })]));
}

async function load(name) {
    const reply = await fetch("data/" + name + ".json");
    if (!reply.ok) {
        throw new Error(name);
    }
    return reply.json();
}

async function start() {
    layers();
    show();
    addEventListener("hashchange", show);
    try {
        const [engine, game, story, notes, meta, docs] = await Promise.all(["engine", "game", "flows", "classes", "meta", "docs"].map(load));
        library = docs;
        diagrams([...meta.diagrams].sort((one, other) => Number(other.file === "system-map.svg") - Number(one.file === "system-map.svg")));
        docList();
        show();
        const folders = { ...engine.folders, ...game.folders };
        const files = { ...engine.files, ...game.files };
        byId("stamp").textContent = "Code at " + meta.commit + ", " + meta.date;
        modules({ ...engine.modules, ...game.modules });
        flows(story.flows);
        tree(folders, files, "");
        classes(notes, "");
        byId("file-search").oninput = (event) => tree(folders, files, event.target.value);
        byId("class-search").oninput = (event) => classes(notes, event.target.value);
        byId("timeline").append(...story.history.map((item) => el("li", { className: "card" }, el("h3", { textContent: item.when + ": " + item.change }), facts([["Why", item.why], ["Impact", item.impact], ["Where", item.ref]]))));
    } catch (error) {
        byId("stamp").textContent = "Part of the guide did not load (" + error.message + "). Reload the page.";
    }
}

start();
