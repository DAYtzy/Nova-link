FROM debian:bookworm
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential cmake git ca-certificates \
    libboost-all-dev libssl-dev libpq-dev zlib1g-dev
RUN git clone --depth 1 --branch 4.11.4 https://github.com/emweb/wt.git /tmp/wt \
 && cmake -S /tmp/wt -B /tmp/wt/build -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_EXAMPLES=OFF -DBUILD_TESTS=OFF \
    -DENABLE_SSL=ON -DENABLE_POSTGRES=ON -DENABLE_SQLITE=OFF \
    -DENABLE_MYSQL=OFF -DENABLE_FIREBIRD=OFF -DCONNECTOR_FCGI=OFF \
 && cmake --build /tmp/wt/build -j2 \
 && cmake --install /tmp/wt/build \
 && ldconfig && rm -rf /tmp/wt
WORKDIR /app
COPY CMakeLists.txt main.cpp models.h ./
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j2 \
 && mkdir docroot && cp -r /usr/local/share/Wt/resources docroot/
# Viewport untuk HP (addMetaHeader diabaikan Wt saat JavaScript aktif)
RUN printf '%s' '<server><application-settings location="*"><head-matter><meta name="viewport" content="width=device-width, initial-scale=1"/></head-matter></application-settings></server>' > wt_config.xml
RUN useradd -r nova
USER nova
CMD ["sh", "-c", "exec ./build/nova -c /app/wt_config.xml --docroot '/app/docroot;/resources' --http-address 0.0.0.0 --http-port ${PORT:-80}"]
