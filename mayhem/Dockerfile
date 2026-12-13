# syntax=docker/dockerfile:1.7
# Commit image for MediaPipe (Bazel build). See mayhem/build.sh.
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG MAYHEM_JOBS=

# Bazel needs a JDK for rules_java's local_jdk (analysis fails without one),
# patch for patched http_archives, and python3 for repository rules.
USER root
RUN [ -n "$SOURCE_DATE_EPOCH" ] && repro-sources-list.sh || true ; \
    apt-get update && apt-get install -yq --no-install-recommends \
        openjdk-21-jdk-headless patch python3 unzip zip git ca-certificates curl \
 && rm -rf /var/lib/apt/lists/*
ENV JAVA_HOME=/usr/lib/jvm/java-21-openjdk-amd64

# Bazel 7.7.0 (.bazelversion), pinned by sha256. Its state (install base,
# fetched external repositories = the dependency cache, outputs) lives under
# /opt/toolchains/bazel, owned by mayhem so the offline re-run can use it.
ARG BAZEL_VERSION=7.7.0
ARG BAZEL_SHA256=fe7e799cbc9140f986b063e06800a3d4c790525075c877d00a7112669824acbf
RUN mkdir -p /opt/toolchains/bazel/bin \
 && curl -fsSL -o /opt/toolchains/bazel/bin/bazel \
      https://github.com/bazelbuild/bazel/releases/download/${BAZEL_VERSION}/bazel-${BAZEL_VERSION}-linux-x86_64 \
 && echo "${BAZEL_SHA256}  /opt/toolchains/bazel/bin/bazel" | sha256sum -c - \
 && chmod 0755 /opt/toolchains/bazel/bin/bazel \
 && chown 2000:2000 /opt/toolchains/bazel
ENV PATH=/opt/toolchains/bazel/bin:$PATH

USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN bash mayhem/build.sh
RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
