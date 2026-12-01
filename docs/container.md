# Container development

## Open in VS Code

Prerequisites: an x86-64 Windows or Linux host, Docker running Linux containers,
VS Code, and the **Dev Containers** extension. On Windows, use Docker Desktop
with its WSL 2 backend. On Linux, your user must be able to run Docker.
The initial build needs internet access and several GB of disk space for NCS,
the SDK, and Docker's build cache. ARM hosts are not validated.

1. Clone the repository and open its root folder in VS Code.
2. Run **Dev Containers: Reopen in Container** from the command palette.
3. Wait for the first local image build and the lightweight environment check.
4. In the container terminal, run `./scripts/run-demo.sh`.

You do not need to install west, Renode, or a firmware toolchain on the host.
Edit `app/` normally: the repository is a bind mount, so edits also appear on
the host. The container runs as `developer`; Dev Containers adjusts its UID to
match Linux hosts. The startup check installs nothing and never runs `west update`.

## Build, test, and inspect results

VS Code's **Terminal: Run Task** menu provides:

| Task | Output relative to this repository |
| --- | --- |
| Container: build firmware (also Ctrl+Shift+B) | `build/container/app/` |
| Container: run Renode demo | `build/container/tests/system/` |
| Container: test IMU (native_sim) | `build/container/tests/imu/` |
| Container: test Unity and CMock (native_sim) | `build/container/tests/uc/` |
| Container: generate documentation | `docs/_build/html/` |

Equivalent firmware build, from the container terminal:

```sh
cd /workspace
west build --no-sysbuild -b nrf52840dk/nrf52840/renode \
  -d zephyr-testing-framework/build/container/app zephyr-testing-framework/app
```

Subsequent builds can use `west build -d zephyr-testing-framework/build/container/app`.
Add `-p always` when you need a pristine rebuild. Container paths deliberately
avoid the existing Windows `build/app` cache.

Run the system demo from the repository root:

```sh
./scripts/run-demo.sh
```

It runs the existing `renode.i2c.sensor` scenario with Twister's **robot** harness
and Linux Renode. No application or Robot-test copies are created. Extra Twister
arguments may be supplied, for example `./scripts/run-demo.sh -j 2`.
The script returns Twister's exit code, including failures.

Results remain in the host checkout after the container stops:

- `build/container/tests/system/twister.json`: machine-readable summary.
- `build/container/tests/system/twister.xml`: JUnit results.
- `build/container/tests/system/twister.log`: orchestration log.
- Per-scenario directories: build/handler logs and Robot `report.html`, `log.html`,
  and `output.xml`. Locate them with
  `find build/container/tests/system -name report.html -o -name log.html`.

Open the HTML reports in a host browser. Repeated Twister runs keep earlier
output in numbered sibling directories. Generated outputs are Git-ignored.

IntelliSense uses the firmware compilation database after the first build.
Existing, ignored `.vscode/settings.json` or `c_cpp_properties.json` files from a
Windows setup can override container settings. If present, update their compiler
to `/opt/zephyr-sdk-1.0.1/gnu/arm-zephyr-eabi/bin/arm-zephyr-eabi-gcc` and compilation
database to `${workspaceFolder}/build/container/app/compile_commands.json`, or
remove those local overrides when working exclusively in the container.

## Debug firmware in Renode

Build the firmware first, then open a container terminal and run:

```sh
renode --console --disable-xwt
```

In the Renode monitor, enter:

```text
$elf=@/workspace/zephyr-testing-framework/build/container/app/zephyr/zephyr.elf
include @/workspace/zephyr-testing-framework/boards/nordic/nrf52840dk/support/nrf52840_lsm6dso.resc
machine StartGdbServer 3333 true
```

Select **Container: attach to Renode GDB (3333)** in VS Code's Run and Debug panel.
Set breakpoints and continue execution. The GDB server stays inside the container;
no host port mapping is needed. See [Renode's GDB guide](https://renode.readthedocs.io/en/latest/debugging/gdb.html)
for monitor commands. Physical probe debugging requires host-specific USB access
and probe tools; this setup provides the Renode development path.

## How the image and workspace are managed

The Dockerfile builds the tools and west workspace once:

```text
/opt/venv/                          Python tools, including west and Robot
/opt/renode-venv/                   Renode's isolated Python test dependencies
/opt/zephyr-sdk-1.0.1/              Linux ARM cross-toolchain
/opt/ztf/                          Image manifest and resolved version records
/workspace/
|-- .west/
|-- nrf/, zephyr/, modules/, ...    Dependencies fetched while building the image
`-- zephyr-testing-framework/      Your local checkout, bind-mounted at startup
```

| Component | Source of version |
| --- | --- |
| Ubuntu | `24.04` in `docker/Dockerfile` (Python 3.12) |
| NCS | Commit `aa73761e2d9f77f727009384baa7ecde615c9ee6` in `west.yml` |
| Zephyr and active modules | Imported NCS manifest; resolved in `/opt/ztf/west-frozen.yml` |
| Zephyr SDK | `1.0.1`, checksum-verified release download |
| Renode | `1.17.0`, checksum-verified Debian package |
| west / Robot Framework | `1.5.0` / `6.1` in `docker/requirements.txt` |
| Other Python dependencies | Pinned SDK/Renode requirement files, with installed versions recorded in `/opt/ztf/python-packages.txt` |

The image uses upstream SDK requirements instead of the older root
`requirements.txt` snapshot. Renode's Python tools use a separate virtual
environment because its RESD utility pins a `construct` version that conflicts
with NCS. The `renode-test` launcher selects that environment automatically;
its installed packages are recorded in `/opt/ztf/renode-python-packages.txt`.
OS updates and transitive Python dependencies are
resolved at image build time; this is not a bit-for-bit locked image.
Only the ARM SDK toolchain is installed, plus native host compilers for native_sim.

Normal source edits require only a firmware rebuild or test rerun. Changes to
`west.yml`, the Dockerfile, or Docker requirements require **Dev Containers:
Rebuild Container**. The startup check detects a manifest mismatch. Update the
manifest pin deliberately and rebuild the image rather than running `west update`
at each startup. SDK changes made manually inside a running container are lost
when it is recreated; repository edits and reports are retained on the host.

`.dockerignore` excludes firmware and generated outputs from the image build
context. This keeps application changes from invalidating dependency layers.
Images are built locally for now; no registry, publishing, or CI is configured.

## Docker without VS Code

Build once from the repository root (the same command works in Bash and PowerShell):

```sh
docker build --platform linux/amd64 -f docker/Dockerfile -t zephyr-testing-framework:dev .
```

Run the demo from Bash on Linux, preserving host ownership of build results:

```sh
docker run --rm --platform linux/amd64 --user "$(id -u):$(id -g)" \
  --mount "type=bind,source=$(pwd),target=/workspace/zephyr-testing-framework" \
  zephyr-testing-framework:dev bash scripts/run-demo.sh
```

From PowerShell on Windows:

```powershell
docker run --rm --platform linux/amd64 --mount "type=bind,source=$($PWD.Path),target=/workspace/zephyr-testing-framework" zephyr-testing-framework:dev bash scripts/run-demo.sh
```

Replace `bash scripts/run-demo.sh` with `bash` and add `-it` to `docker run` for an
interactive shell. Dev Containers remains the recommended route for matching
Linux user IDs, editor tools, and the debugging configuration.

## Validation record

Validated on 2026-10-27 using Docker Desktop on Windows, Linux/amd64 containers,
and the VS Code Dev Containers CLI 0.83.3:

- Local Docker image build and fresh Dev Container startup passed.
- Firmware build passed; the SDK checkout remained unmodified.
- Existing Twister + Renode + Robot scenario: 1/1 test passed.
- Existing IMU native_sim suite passed. See the testing guide for current coverage.
- GDB connected to Renode and stopped at a breakpoint in `main`.
- ShellCheck, demo failure-exit propagation, and Doxygen generation passed.
- Bind-mounted reports remained available after container recreation.

The VS Code graphical debugger interface, physical probes, and operation on a
native Linux host have not been manually validated. The container startup was
validated through the same extension's CLI; no Windows-specific Zephyr patches
were applied.
