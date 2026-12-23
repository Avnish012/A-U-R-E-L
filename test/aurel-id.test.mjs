import test from "node:test";
import assert from "node:assert/strict";
import { Readable } from "node:stream";
import { mkdtemp, rm } from "node:fs/promises";
import os from "node:os";
import path from "node:path";
import { createAurelId } from "../server/aurel-id.mjs";

async function fixture(t) {
  const dir = await mkdtemp(path.join(os.tmpdir(), "aurel-id-test-"));
  t.after(() => rm(dir, { recursive: true, force: true }));
  const id = createAurelId(dir, req => ["127.0.0.1", "::1", "::ffff:127.0.0.1"].includes(req.socket.remoteAddress));
  await id.load();
  return { dir, id };
}

async function call(id, method, pathname, body = {}, token = "", ip = "127.0.0.1") {
  const req = Readable.from(method === "GET" || method === "DELETE" ? [] : [JSON.stringify(body)]);
  req.method = method;
  req.url = pathname;
  req.headers = token ? { authorization: "Bearer " + token } : {};
  req.socket = { remoteAddress: ip };
  const result = { status: 0, headers: {}, body: "" };
  const res = {
    writeHead(status, headers) { result.status = status; result.headers = headers; return this; },
    end(value = "") { result.body = String(value); }
  };
  await id.route(req, res, new URL(pathname, "http://localhost"));
  result.json = result.body ? JSON.parse(result.body) : {};
  return result;
}

test("création locale, persistance et connexion AUREL ID", async t => {
  const { dir, id } = await fixture(t);
  const setup = await call(id, "POST", "/api/auth/setup", { username: "owner", password: "correct-horse-battery-staple" });
  assert.equal(setup.status, 201);
  assert.ok(setup.json.token);
  assert.equal((await call(id, "POST", "/api/auth/setup", { username: "other", password: "correct-horse-battery-staple" })).status, 409);

  const restarted = createAurelId(dir, () => true);
  await restarted.load();
  assert.equal((await call(restarted, "GET", "/api/auth/me", {}, setup.json.token)).status, 200);
  const login = await call(restarted, "POST", "/api/auth/login", { username: "OWNER", password: "correct-horse-battery-staple", deviceName: "TV salon", deviceType: "android-tv" });
  assert.equal(login.status, 200);
  assert.ok(login.json.token);
  assert.equal((await call(restarted, "POST", "/api/auth/login", { username: "owner", password: "incorrect-password" })).status, 401);
});

test("jumelage à usage unique et révocation d'un téléviseur", async t => {
  const { id } = await fixture(t);
  const setup = await call(id, "POST", "/api/auth/setup", { username: "owner", password: "correct-horse-battery-staple" });
  const pair = await call(id, "POST", "/api/auth/pair/create", {}, setup.json.token);
  assert.equal(pair.status, 201);
  assert.match(pair.json.code, /^\d{6}$/);

  const claim = await call(id, "POST", "/api/auth/pair/claim", { code: pair.json.code, deviceName: "TV chambre", deviceType: "android-tv" }, "");
  assert.equal(claim.status, 200);
  assert.equal((await call(id, "POST", "/api/auth/pair/claim", { code: pair.json.code })).status, 401);
  assert.equal((await call(id, "GET", "/api/auth/me", {}, claim.json.token)).status, 200);

  const devices = await call(id, "GET", "/api/auth/devices", {}, setup.json.token);
  const tv = devices.json.devices.find(device => device.name === "TV chambre");
  assert.ok(tv);
  assert.equal((await call(id, "DELETE", "/api/auth/devices/" + tv.deviceId, {}, setup.json.token)).status, 200);
  assert.equal((await call(id, "GET", "/api/auth/me", {}, claim.json.token)).status, 401);
});

test("la configuration initiale est réservée au PC serveur", async t => {
  const { id } = await fixture(t);
  const response = await call(id, "POST", "/api/auth/setup", { username: "owner", password: "correct-horse-battery-staple" }, "", "192.168.1.20");
  assert.equal(response.status, 403);
});
