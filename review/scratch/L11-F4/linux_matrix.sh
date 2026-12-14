#!/bin/sh
# linux_matrix.sh <image> <finding-id>...: runs the harness's own sn-setup and sn-matrix for the
# given findings inside a local container. The boost tree is mounted read-only; a writable copy of
# include/, review/harness and the findings is made under /tmp/sn inside the container.
img=$1; shift
ids="$*"
docker run --rm -v /Users/mattborland/Documents/boost:/boost:ro "$img" sh -c '
    set -e
    mkdir -p /tmp/sn/review/findings && cd /tmp/sn
    cp -r /boost/libs/safe_numbers/include .
    cp -r /boost/libs/safe_numbers/review/harness review/
    for id in '"$ids"'; do cp -r /boost/libs/safe_numbers/review/findings/$id review/findings/; done
    BOOST_ROOT=/boost sh review/harness/bin/sn-setup > /tmp/setup.log 2>&1 || { tail -n 30 /tmp/setup.log; exit 2; }
    grep -h "SN_GCC=\|SN_CLANG=\|SN_FUZZ_CLANG=" review/deps/*/env.sh || true
    cat review/deps/*/configs.txt | cut -c1-90
    for id in '"$ids"'; do
        echo "=== $id"
        sh review/harness/bin/sn-matrix review/findings/$id/run.sh || true
    done
'
