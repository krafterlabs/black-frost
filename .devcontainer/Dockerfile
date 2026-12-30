FROM mcr.microsoft.com/devcontainers/base:ubuntu-24.04@sha256:d94c97dd9cacf183d0a6fd12a8e87b526e9e928307674ae9c94139139c0c6eae

ARG TARGETARCH
ARG LLVM=20
ARG SHFMT_VERSION=3.15.0
ARG SHELLCHECK_VERSION=0.12.0
ARG ACTIONLINT_VERSION=1.7.12
ARG BLACK_VERSION=24.10.0

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        ccache clang-${LLVM} clang-format-${LLVM} clang-tidy-${LLVM} clangd-${LLVM} llvm-${LLVM} cmake ninja-build \
        glslang-tools spirv-cross graphviz trash-cli pipx xz-utils \
        libgl1-mesa-dev libx11-dev libxcursor-dev libxi-dev libxinerama-dev libxrandr-dev \
    && rm -rf /var/lib/apt/lists/*

RUN case "${TARGETARCH:-amd64}" in \
        amd64) shfmt=f2492d84c0608cccadabf7b1f94f0b669352f17c5d19ecac5f1418b6835f5e41 \
            actionlint=8aca8db96f1b94770f1b0d72b6dddcb1ebb8123cb3712530b08cc387b349a3d8 \
            shellcheck=28827970d4166f58329182a0593f506ea54b40e34f18414ff43392baff9dc754 machine=x86_64 ;; \
        arm64) shfmt=80d76b688845a088c186a33842ab92678de473535e8c4a52a8777d0c69bd435a \
            actionlint=325e971b6ba9bfa504672e29be93c24981eeb1c07576d730e9f7c8805afff0c6 \
            shellcheck=ce1d8583a588c1065afc6808ee2d80746d463228323281e625300b3c5df35491 machine=aarch64 ;; \
        *) exit 1 ;; \
    esac \
    && arch="${TARGETARCH:-amd64}" \
    && curl -sSLfo /usr/local/bin/shfmt \
        "https://github.com/mvdan/sh/releases/download/v${SHFMT_VERSION}/shfmt_v${SHFMT_VERSION}_linux_${arch}" \
    && echo "$shfmt  /usr/local/bin/shfmt" | sha256sum -c - \
    && curl -sSLfo /tmp/actionlint.tar.gz \
        "https://github.com/rhysd/actionlint/releases/download/v${ACTIONLINT_VERSION}/actionlint_${ACTIONLINT_VERSION}_linux_${arch}.tar.gz" \
    && echo "$actionlint  /tmp/actionlint.tar.gz" | sha256sum -c - \
    && tar -xzf /tmp/actionlint.tar.gz -C /usr/local/bin actionlint \
    && rm /tmp/actionlint.tar.gz \
    && chmod +x /usr/local/bin/shfmt \
    && curl -sSLfo /tmp/shellcheck.tar.xz \
        "https://github.com/koalaman/shellcheck/releases/download/v${SHELLCHECK_VERSION}/shellcheck-v${SHELLCHECK_VERSION}.linux.${machine}.tar.xz" \
    && echo "$shellcheck  /tmp/shellcheck.tar.xz" | sha256sum -c - \
    && tar -xJf /tmp/shellcheck.tar.xz -C /usr/local/bin --strip-components=1 "shellcheck-v${SHELLCHECK_VERSION}/shellcheck" \
    && rm /tmp/shellcheck.tar.xz

RUN export PIPX_HOME=/opt/pipx PIPX_BIN_DIR=/usr/local/bin \
    && pipx install "black==${BLACK_VERSION}"

RUN install -d -o vscode -g vscode /home/vscode/.cache /home/vscode/.cache/ccache

ENV CC=clang \
    CXX=clang++ \
    CCACHE_DIR=/home/vscode/.cache/ccache \
    CCACHE_MAXSIZE=1G \
    PATH=/usr/lib/llvm-${LLVM}/bin:${PATH}
