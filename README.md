# Echo example. Interaction between two entities.

Minimal example of interaction between two entities (IPC).

For details, please refer to the
[documentation](https://click.kaspersky.com/?hl=en-us&link=online_help&pid=kos&version=2.0&customization=KCE&helpid=echo_example).

# Prerequisites

Before you begin, ensure that you have met the following requirements:

  - You have installed the latest version of [KasperskyOS Community
    Edition](https://os.kaspersky.com/development/download/).
  - You have Ubuntu 24.04 LTS "Noble Numbat" x64.
  - You have run the `source
    /opt/KasperskyOS-Community-Edition-<version>/common/set_env.sh` to
    make all the required environment variables available in the current
    session.

# Usage

To build the example, execute the following
    commands:

    $ cmake -B build -D CMAKE_TOOLCHAIN_FILE="$KOSCEDIR/toolchain/share/toolchain-aarch64-kos.cmake"
    $ cmake --build build --target sim

where:

  - `sim` creates a KasperskyOS-based solution image for QEMU that
    includes the example and runs it.

© 2026 AO Kaspersky Lab
