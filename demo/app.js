const $ = (s) => document.querySelector(s),
  form = $("form"),
  result = $("output");
let seq = 0;
async function run(e) {
  e?.preventDefault();
  const id = ++seq;
  $("#alert").textContent = "";
  try {
    const r = await fetch("/run", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(inputs()),
      signal: AbortSignal.timeout(5000),
    });
    const data = await r.json();
    if (id !== seq) return;
    if (data.error) throw Error(data.error);
    show(data);
  } catch (error) {
    if (id === seq) {
      result.textContent = "—";
      $("#alert").textContent = error.message;
    }
  }
}
form.onsubmit = run;
const val = $("#value"),
  op = $("#op");
function inputs() {
  return { value: val.value.trim(), op: op.value };
}
function show(data) {
  result.textContent = data.value;
  $("#notes").textContent =
    (data.bits[3] >>> 31 ? "Negative" : "Positive") +
    " input · Scale " +
    data.scale;
  $("#bits").replaceChildren();
  data.bits.forEach((word, i) => {
    const row = document.createElement("div");
    row.textContent = ["Low", "Mid", "High", "Flags"][i];
    row.title = "0x" + word.toString(16).padStart(8, "0");
    for (const bit of word.toString(2).padStart(32, "0")) {
      const b = document.createElement("i");
      b.className = +bit ? "on" : "";
      row.append(b);
    }
    row.setAttribute("aria-label", row.textContent + " " + word);
    $("#bits").append(row);
  });
}
for (const btn of document.querySelectorAll("[data-v]"))
  btn.onclick = () => {
    val.value = btn.dataset.v;
    run();
  };
op.onchange = () => {
  run();
};
val.oninput = () => {
  seq++;
  $("#notes").textContent = "";
  $("#bits").replaceChildren();
  result.textContent = "—";
};
run();
