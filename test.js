//
// Self-check: opens TCP connections over IPv4 and IPv6 loopback and verifies
// that both ends are found, with this process as the owning program.
//

const assert = require("assert");
const fs = require("fs");
const net = require("net");
const pfnc = require("./index.js");

function connect(host) {
  return new Promise((resolve, reject) => {
    const server = net.createServer();

    server.on("error", reject);
    server.listen(0, host, () => {
      const client = net.connect(server.address().port, host, () => {
        resolve({ server, client });
      });
      client.on("error", reject);
    });
  });
}

function samePath(path) {
  return fs.realpathSync(path) === fs.realpathSync(process.execPath);
}

async function check(host) {
  const { server, client } = await connect(host);
  const serverPort = server.address().port;
  const clientPort = client.localPort;

  try {
    // The lookup the server side does on an accepted connection.
    const peer = pfnc.scan({ origin: "local", port: clientPort });
    assert.strictEqual(peer.length, 1, `${host}: one owner of the client port`);
    assert.strictEqual(peer[0].pid, process.pid, `${host}: pid of client`);
    assert.strictEqual(peer[0].port, serverPort, `${host}: port of the other end`);
    assert.ok(samePath(peer[0].path), `${host}: path of client (${peer[0].path})`);

    const clients = pfnc.scan({ origin: "remote", port: serverPort });
    assert.strictEqual(clients.length, 1, `${host}: one client of the server port`);
    assert.strictEqual(clients[0].origin, "client");
    assert.strictEqual(clients[0].port, clientPort);
    assert.strictEqual(clients[0].pid, process.pid);

    const both = pfnc.scan({ origin: "both", port: serverPort });
    assert.ok(both.length >= 2, `${host}: both ends of the server port`);
  } finally {
    client.destroy();
    server.close();
  }

  console.log(`ok ${host}`);
}

(async () => {
  assert.throws(() => pfnc.scan(), TypeError);
  assert.throws(() => pfnc.scan(1), TypeError);
  assert.throws(() => pfnc.scan({ origin: 1, port: 1 }), TypeError);
  assert.throws(() => pfnc.scan({ origin: "other", port: 1 }), TypeError);
  assert.throws(() => pfnc.scan({ origin: "local", port: "1" }), TypeError);

  await check("127.0.0.1");
  await check("::1");
})().catch((error) => {
  console.error(error);
  process.exit(1);
});
