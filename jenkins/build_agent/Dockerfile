FROM ubuntu:latest
USER root
RUN apt-get update && apt-get -y install ninja-build
# CMake FetchContent needs git to
RUN apt-get update && apt-get -y install git
RUN apt-get update && apt-get -y install build-essential
RUN apt-get update && apt-get -y install wget
RUN rm -rf /var/lib/apt/lists/*
ARG CMAKE_VERSION
ARG CPU_ARCH
RUN wget --quiet https://github.com/Kitware/CMake/releases/download/v${CMAKE_VERSION}/cmake-${CMAKE_VERSION}-linux-${CPU_ARCH}.tar.gz \
        --output-document=/tmp/cmake.tar.gz \
    && mkdir /opt/cmake-${CMAKE_VERSION} \
    && tar -xzf /tmp/cmake.tar.gz --strip-components=1 --directory=/opt/cmake-${CMAKE_VERSION} \
    && ln --symbolic /opt/cmake-${CMAKE_VERSION}/bin/* /usr/local/bin \
    && rm /tmp/cmake.tar.gz
