FROM debian:bookworm-slim AS build

RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential \
        cmake \
        pkg-config \
        liblua5.4-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY CMakeLists.txt ./
COPY src ./src
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j

FROM debian:bookworm-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
        liblua5.4-0 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY --from=build /src/build/logmon /usr/local/bin/logmon
COPY rules ./rules
COPY samples ./samples
COPY tools ./tools

ENTRYPOINT ["logmon"]
CMD ["--rules", "rules/http.lua", "--file", "samples/access.log"]
