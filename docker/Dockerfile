# syntax=docker/dockerfile:1
# The pinned Zephyr checkout needs Python >= 3.12 and Zephyr SDK >= 1.0.0.
FROM ubuntu:24.04

ARG DEBIAN_FRONTEND=noninteractive
ARG TARGETARCH
ENV TZ=UTC LANG=C.UTF-8 LC_ALL=C.UTF-8
SHELL ["/bin/bash", "-o", "pipefail", "-c"]

# This first image targets x86-64 Linux (including Docker Desktop on Windows).
RUN test "${TARGETARCH:-amd64}" = amd64 && \
    apt-get update && apt-get install -y --no-install-recommends \
      ca-certificates curl wget git cmake ninja-build gperf ccache dfu-util \
      device-tree-compiler xz-utils file make build-essential gcc-multilib g++-multilib \
      python3-dev python3-venv python3-pip python3-tk \
      libsdl2-dev libmagic1 protobuf-compiler jq ruby ruby-dev \
      libicu-dev libfftw3-dev libusb-1.0-0 libglib2.0-0 libgl1 \
      doxygen graphviz gdb openocd clangd shellcheck sudo unzip \
    && rm -rf /var/lib/apt/lists/*

# Use a venv rather than modifying Ubuntu's externally-managed Python.
ENV VIRTUAL_ENV=/opt/venv
ENV PATH="/opt/venv/bin:${PATH}"
RUN python3 -m venv /opt/venv
COPY docker/requirements.txt /opt/container-requirements.txt
RUN pip install --no-cache-dir -r /opt/container-requirements.txt

# Renode installation is a single .deb package, but it requires a few extra libraries.
ARG RENODE_VERSION=1.17.0
ARG RENODE_SHA256=c46af81bdb94f0ee6c817e03aed8c8e115a8549f3c666fd0369efdca08e62083
RUN curl --fail --location --retry 3 \
      "https://github.com/renode/renode/releases/download/v${RENODE_VERSION}/renode_${RENODE_VERSION}_amd64.deb" \
      -o /tmp/renode.deb && \
    echo "${RENODE_SHA256}  /tmp/renode.deb" | sha256sum -c - && \
    apt-get update && apt-get install -y --no-install-recommends /tmp/renode.deb && \
    rm -f /tmp/renode.deb && rm -rf /var/lib/apt/lists/*

# Zephyr SDK installation and toolchain    
ARG ZEPHYR_SDK_VERSION=1.0.1
ARG ZEPHYR_SDK_SHA256=ca9bc0ff66fafca1dac9d592a36d953cf16d096a9d09b1c0357f021cf9f6a7eb
ARG ARM_TOOLCHAIN_SHA256=21b85981cb5a1818d9bc53d82af80f208946ec038b982ff1907287572ed3a634
ENV ZEPHYR_SDK_INSTALL_DIR=/opt/zephyr-sdk-${ZEPHYR_SDK_VERSION}
ENV ZEPHYR_TOOLCHAIN_VARIANT=zephyr
ENV PATH="${ZEPHYR_SDK_INSTALL_DIR}/gnu/arm-zephyr-eabi/bin:${PATH}"
RUN curl --fail --location --retry 3 \
      "https://github.com/zephyrproject-rtos/sdk-ng/releases/download/v${ZEPHYR_SDK_VERSION}/zephyr-sdk-${ZEPHYR_SDK_VERSION}_linux-x86_64_minimal.tar.xz" \
      -o /tmp/zephyr-sdk.tar.xz && \
    echo "${ZEPHYR_SDK_SHA256}  /tmp/zephyr-sdk.tar.xz" | sha256sum -c - && \
    tar -xf /tmp/zephyr-sdk.tar.xz -C /opt && rm /tmp/zephyr-sdk.tar.xz && \
    curl --fail --location --retry 3 \
      "https://github.com/zephyrproject-rtos/sdk-ng/releases/download/v${ZEPHYR_SDK_VERSION}/toolchain_gnu_linux-x86_64_arm-zephyr-eabi.tar.xz" \
      -o /tmp/arm-toolchain.tar.xz && \
    echo "${ARM_TOOLCHAIN_SHA256}  /tmp/arm-toolchain.tar.xz" | sha256sum -c - && \
    mkdir -p "${ZEPHYR_SDK_INSTALL_DIR}/gnu" && \
    tar -xf /tmp/arm-toolchain.tar.xz -C "${ZEPHYR_SDK_INSTALL_DIR}/gnu" && \
    rm /tmp/arm-toolchain.tar.xz && \
    "${ZEPHYR_SDK_INSTALL_DIR}/setup.sh" -h -c

# Match the usual Linux host UID; Dev Containers can adjust it for other hosts.
RUN if id ubuntu &>/dev/null; then userdel -r ubuntu; fi && \
    groupadd --gid 1000 developer && \
    useradd --uid 1000 --gid 1000 --create-home --shell /bin/bash developer && \
    echo 'developer ALL=(ALL) NOPASSWD:ALL' > /etc/sudoers.d/developer && \
    chmod 0440 /etc/sudoers.d/developer && \
    mkdir -p /workspace/zephyr-testing-framework /opt/ztf && \
    chown -R developer:developer /workspace /opt/ztf && \
    git config --system --add safe.directory /workspace/zephyr-testing-framework

ENV ZEPHYR_BASE=/workspace/zephyr
WORKDIR /workspace
USER developer

# Only the manifest participates in this expensive layer. Firmware edits do not
# invalidate SDK downloads. The host checkout replaces this placeholder at run time.
COPY --chown=developer:developer west.yml /workspace/zephyr-testing-framework/west.yml
RUN west init -l zephyr-testing-framework && \
    west update --narrow -o=--depth=1 && \
    west zephyr-export
RUN west manifest --freeze --active-only > /opt/ztf/west-frozen.yml && \
    west list -f '{abspath}' > /opt/ztf/project-paths.txt && \
    cp zephyr-testing-framework/west.yml /opt/ztf/west.yml

USER root
# These image-owned checkouts remain trusted when Dev Containers changes the UID.
RUN while IFS= read -r project; do \
      git config --system --add safe.directory "$project"; \
    done < /opt/ztf/project-paths.txt

RUN pip install --no-cache-dir -c /opt/container-requirements.txt \
      -r zephyr/scripts/requirements-base.txt \
      -r zephyr/scripts/requirements-build-test.txt \
      -r zephyr/scripts/requirements-run-test.txt \
      -r nrf/scripts/requirements.txt && \
    pip check && pip freeze > /opt/ztf/python-packages.txt

# Renode's RESD tools pin construct==2.10.68, while NCS requires >=2.10.70.
# Different environments for Renode and NCS to avoid conflicts. 
RUN python3 -m venv /opt/renode-venv && \
    /opt/renode-venv/bin/pip install --no-cache-dir -c /opt/container-requirements.txt \
      --upgrade pip setuptools wheel && \
    /opt/renode-venv/bin/pip install --no-cache-dir -c /opt/container-requirements.txt \
      -r /opt/renode/tests/requirements.txt && \
    /opt/renode-venv/bin/pip check && \
    /opt/renode-venv/bin/pip freeze > /opt/ztf/renode-python-packages.txt && \
    test -x /usr/bin/renode-test
COPY --chmod=755 docker/renode-test.sh /usr/local/bin/renode-test
RUN renode --version && renode-test --help >/dev/null && \
    arm-zephyr-eabi-gcc --version && west --version

USER developer
WORKDIR /workspace/zephyr-testing-framework
CMD ["sleep", "infinity"]
