# Security

RemotePad is designed for use on a trusted private network.

- The local control and screen endpoints use HTTP, so traffic is not encrypted.
- Direct Wi-Fi mode uses a random token for each session.
- The token is printed as part of the launch URL. Keep that URL private.
- Do not forward the listener port to the public internet.
- `Windows/apps.local.json` is ignored by Git because it may contain private local file paths. Store personal settings there.
- Change the example ESP32 access point password before flashing the sketch.

To report a security issue, use a private vulnerability report if the repository has that feature enabled. Avoid posting exploitable details in a public issue.
