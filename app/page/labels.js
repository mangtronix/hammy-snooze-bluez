// Hammy's names on the drawn FM-1, with the FM-1's own small above them; a control Hammy does not use is faint
Object.entries({ MASTER: "volume", SELECT: "instrument", PRESETS: "preset", ALGORITHM: "chords", KNOB1: "tempo",
                 KNOB2: "beats", KNOB3: "keys", KNOB4: "blanket" }).forEach(([fm1, name]) => {
  const k = knobs[fm1], own = k.g.querySelector("text");
  own.setAttribute("class", "btn fm1"); own.setAttribute("font-size", 12); own.setAttribute("y", k.y - k.r - 11);
  panel.text(k.g, k.x, k.y + k.r + 22, name, 18, undefined, 700);
  k.name = `${name}, ${k.name}`;
});
Object.entries({ FX: "effect", SEL: "key", ENV: "hammy", LFO: "chkn", EDIT: "bunny", GLO: "kitty", HOME: "reset", SAVE: "",
                 ARP: "outfit", SEQ: "", PLAY: "band", REC: "", "OCT-": "lower", "OCT+": "higher" }).forEach(([fm1, name]) => {
  const b = buttons[fm1], [own, two] = b.g.querySelectorAll("text"), r = b.g.querySelector("rect");
  const y = +r.getAttribute("y"), h = +r.getAttribute("height");
  if (two) two.remove();
  own.setAttribute("class", "btn fm1"); own.setAttribute("font-size", 11);
  own.setAttribute("y", name ? y + h * .34 : y + h / 2 + 4);
  if (name) { panel.text(b.g, own.getAttribute("x"), y + h * .76, name, 14.5, undefined, 700).setAttribute("letter-spacing", 0); b.name = `${name}, ${b.name}`; }
  else b.g.classList.add("unused");
});
