import assert from "node:assert/strict";
const url = process.argv[2] || "http://localhost:8787";
const test = crypto.randomUUID();
let cookie = "";
async function req(path, method = "GET", data, expected = 200) {
  const isForm = data instanceof FormData;
  const res = await fetch(url + "/api/" + path, {
    method,
    headers: {
      origin: url,
      cookie,
      ...(!isForm && data ? { "Content-Type": "application/json" } : {}),
    },
    body: isForm ? data : JSON.stringify(data),
  });
  console.log(method, path, res.status);
  if (res.status !== expected) console.log((await res.text()).slice(0, 160));
  assert.equal(res.status, expected);
  if (res.headers.has("set-cookie"))
    cookie = res.headers
      .getSetCookie()
      .map((s) => s.split(";")[0])
      .join("; ");
  return res;
}
console.log(test);
await req("entries", "GET", undefined, 401);
const signup = async (n) => {
  cookie = "";
  await req("auth/sign-up/email", "POST", {
    email: n + test + "@example.com",
    name: "Test",
    password: crypto.randomUUID(),
  });
  assert.ok(cookie);
  return cookie;
};
const a = await signup("a");
const form = new FormData();
form.set("title", "Test");
form.set(
  "note",
  "A small orange cat sleeps in the sunshine on the cafe windowsill.",
);
form.set("day", "2026-12-31");
const bytes = Buffer.alloc(32044);
bytes.write("RIFF");
bytes.writeUInt32LE(32036, 4);
bytes.write("WAVEfmt ", 8);
bytes.writeUInt32LE(16, 16);
bytes.writeUInt16LE(1, 20);
bytes.writeUInt16LE(1, 22);
bytes.writeUInt32LE(16000, 24);
bytes.writeUInt32LE(32000, 28);
bytes.writeUInt16LE(2, 32);
bytes.writeUInt16LE(16, 34);
bytes.write("data", 36);
bytes.writeUInt32LE(32000, 40);
form.set("audio", new Blob([bytes], { type: "audio/wav" }), "silence.wav");
const id = (await (await req("entries", "POST", form, 201)).json()).id;
const path = "entries/" + id;
assert.deepEqual(
  Buffer.from(await (await req(path + "/audio")).arrayBuffer()),
  bytes,
);
if (process.argv.includes("--ai")) {
  await req(path + "/draw", "POST");
  const image = await (await req(path + "/comic")).arrayBuffer();
  assert.ok(image.byteLength > 1000);
}
await signup("b");
assert.equal((await (await req("entries")).json()).length, 0);
await req(path + "/audio", "GET", undefined, 404);
await req(path, "DELETE", undefined, 404);
cookie = a;
await req(path, "DELETE");
await req(path + "/audio", "GET", undefined, 404);
await req("auth/sign-out", "POST", {});
