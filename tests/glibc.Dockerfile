# The reference environment of the tests: Debian trixie for x86-64, with glibc 2.41.
# Pinned by base image digest so gcc, Criterion, Valgrind and glibc stay reproducible.
ARG BASE=debian:trixie-slim@sha256:8aa5a7bf5a1955bddbe7d74fcdd0b91ab30e74362a8b73af672b0481b35b44a0
FROM ${BASE}
ARG BASE
# Named in ci/functions.json, so the site says where the libraries were checked.
ENV REFERENCE_IMAGE="${BASE}"
# hadolint ignore=DL3008
RUN apt-get -o Acquire::Retries=5 update -qq \
    && apt-get install -y -qq --no-install-recommends gcc libc6-dev make libcriterion-dev valgrind python3 >/dev/null \
    && rm -rf /var/lib/apt/lists/*
