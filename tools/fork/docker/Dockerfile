# Fork build image: everything needed to build the Android APKs on Linux (local Docker Desktop on Windows, or CI).
FROM ubuntu:24.04
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
      ca-certificates curl git unzip xz-utils bzip2 rsync python3 cmake ninja-build make pkg-config \
      openjdk-17-jdk-headless libdigest-sha-perl openssl file \
    && rm -rf /var/lib/apt/lists/*
# Go for tools/gopeed (the pinned Gopeed commit needs go >= 1.25.4; the script sets GOTOOLCHAIN=local)
RUN curl -fsSL https://go.dev/dl/go1.25.4.linux-amd64.tar.gz | tar -C /usr/local -xz
ENV GO=/usr/local/go/bin/go PATH=/usr/local/go/bin:$PATH HOME=/root
COPY provision.sh /opt/provision.sh
RUN bash /opt/provision.sh
RUN git config --global --add safe.directory '*'
WORKDIR /work
