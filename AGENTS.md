# Working on Hammy

Start with `README.md`, then `docs/design.md`. `make help` lists the commands.

- Run `make test` before calling a change done, and `make site` when the page or
  a control changes. `make mac-test` covers the Mac version.
- When a control changes, change it everywhere: `docs/manual.md`, the diagram in
  `app/page/controls.html`, and the Mac keys in `mac/main.c`.
- `base/` is fm1-base at a pinned commit, and `tools/fetch-remotefm1.sh` pins
  RemoteFM1. Read what changed before moving a pin: their code runs on your
  computer.
- Keep firmware images, backups and private paths out of the repo.

## The FM-1

- Ask the owner before writing anything to a device, and before publishing.
- Have a verified backup of the device and a tested way back first.
- Never write below flash address `0x4000`: the boot area.
