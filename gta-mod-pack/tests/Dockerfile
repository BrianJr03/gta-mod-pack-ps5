# Test image for tests/docker.sh. Keep the playwright version equal to the image tag.
FROM mcr.microsoft.com/playwright:v1.66.1-noble
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends gcc libc6-dev make python3 curl netcat-openbsd procps && rm -rf /var/lib/apt/lists/*
RUN mkdir -p /opt/node && cd /opt/node && npm init -y >/dev/null && npm i playwright@1.66.1 typescript@5 acorn@8 >/dev/null
RUN npm i -g playwright@1.66.1 typescript@5 acorn@8 >/dev/null
ENV NODE_PATH=/opt/node/node_modules
WORKDIR /w/gta-mod-pack
