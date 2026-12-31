import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
const base = "http://127.0.0.1:8796/api/";
let cookie = "";
async function user(path, method = "GET", body) {
  const r = await fetch(base + path, {
    method,
    headers: {
      cookie,
      origin: "http://localhost:8796",
      "content-type": "application/json",
    },
    body: JSON.stringify(body),
  });
  assert.ok(r.ok, path + " " + r.status);
  if (r.headers.has("set-cookie"))
    cookie = r.headers
      .getSetCookie()
      .map((s) => s.split(";")[0])
      .join("; ");
  return r;
}
async function signup() {
  cookie = "";
  await user("auth/sign-up/email", "POST", {
    email: crypto.randomUUID() + "@example.com",
    password: crypto.randomUUID(),
    name: "DeviceTest",
  });
  return cookie;
}
const ogg = execFileSync("ffmpeg", [
  "-loglevel",
  "error",
  "-f",
  "lavfi",
  "-i",
  "anullsrc=r=16000:cl=mono",
  "-t",
  "1",
  "-c:a",
  "libopus",
  "-f",
  "ogg",
  "pipe:1",
]);
const a = await signup();
const { token } = await (await user("device", "POST")).json();
const upload = async (key, body = ogg) =>
  (
    await fetch(base + "ingest", {
      method: "POST",
      headers: {
        authorization: "Bearer " + key,
        "x-oat-clip": "ABCDEF1234567890-000001",
        "x-oat-star": "1",
        "x-oat-time": "1704153599",
      },
      body,
    })
  ).status;
assert.equal(await upload("0".repeat(64)), 401);
assert.equal(await upload(token, Buffer.alloc(120)), 415);
assert.deepEqual(
  (await Promise.all([upload(token), upload(token)])).sort(),
  [200, 201],
);
const rows = await (await user("entries")).json();
assert.equal(rows.length, 1);
assert.ok(rows[0].title.startsWith("★"));
assert.equal(rows[0].day, "2024-01-02");
const path = "entries/" + rows[0].id;
assert.deepEqual(
  Buffer.from(await (await user(path + "/audio")).arrayBuffer()),
  ogg,
);
await signup();
assert.equal((await (await user("entries")).json()).length, 0);
assert.equal(
  (await fetch(base + path + "/audio", { headers: { cookie } })).status,
  404,
);
assert.equal(
  (
    await fetch(base + "entries", {
      headers: { authorization: "Bearer " + token },
    })
  ).status,
  401,
);
cookie = a;
await user(path, "DELETE");
assert.equal(await upload(token), 200);
assert.equal((await (await user("entries")).json()).length, 0);
await user("device", "DELETE");
assert.equal(await upload(token), 401);
console.log(
  "Upload, concurrent deduplication, playback bytes, isolation, deletion, revocation OK",
);
