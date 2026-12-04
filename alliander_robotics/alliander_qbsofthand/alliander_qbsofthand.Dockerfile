# SPDX-FileCopyrightText: Alliander N. V.
#
# SPDX-License-Identifier: Apache-2.0
ARG BASE_IMAGE=ubuntu:latest
FROM $BASE_IMAGE AS builder

##############################
# Build stage
##############################

ARG SRC_DIRECTORY
ENV ROS_DISTRO=jazzy

# Install external packages: qbrobotics SoftHand Industry repo ophalen.
# De industry-API zit daarin als vooraf gecompileerde libs (geen broncode om te bouwen).
WORKDIR /$WORKDIR/external
RUN git clone --depth 1 --branch production-humble https://bitbucket.org/qbrobotics/qbshin-ros.git qbshin-ros
# Zoek de benodigde libs en de header en kopieer ze naar een vaste map.
RUN set -e; \
    mkdir -p /$WORKDIR/external/qbdevice-lib/lib /$WORKDIR/external/qbdevice-lib/include; \
    for n in libqbrobotics_driver_IN.a libSerial.a; do \
        f=$(find qbshin-ros -name "$n" | head -n 1); \
        test -n "$f" || exit 1; \
        cp "$f" /$WORKDIR/external/qbdevice-lib/lib/; \
    done; \
    h=$(find qbshin-ros -name qbsofthand_industry_api.h | head -n 1); \
    test -n "$h" || exit 1; \
    cp "$h" /$WORKDIR/external/qbdevice-lib/include/
ENV QBDEVICE_API_DIR=/$WORKDIR/external/qbdevice-lib

# Install alliander packages:
WORKDIR /$WORKDIR/ros
COPY $SRC_DIRECTORY/alliander_core/src/ /$WORKDIR/ros/src
COPY $SRC_DIRECTORY/alliander_qbsofthand/src/ /$WORKDIR/ros/src
COPY $SRC_DIRECTORY/descriptions/alliander_qbsofthand_description/ /$WORKDIR/ros/src/descriptions/qbhand_description/
RUN --mount=type=cache,id=apt-cache,target=/var/cache/apt,sharing=locked --mount=type=cache,id=apt-lists,target=/var/lib/apt,sharing=locked /$WORKDIR/rosdep_install.sh --build
RUN /$WORKDIR/colcon_build.sh

##############################
# Runtime stage
##############################

FROM ${BASE_IMAGE}
ENV ROS_DISTRO=jazzy

# De qbrobotics libs zijn statisch gelinkt, dus de external map is niet nodig in runtime.
WORKDIR /$WORKDIR/ros
COPY --from=builder /$WORKDIR/ros /$WORKDIR/ros
RUN --mount=type=cache,id=apt-cache,target=/var/cache/apt,sharing=locked --mount=type=cache,id=apt-lists,target=/var/lib/apt,sharing=locked /$WORKDIR/rosdep_install.sh --exec

# Finalize
WORKDIR /$WORKDIR
ENTRYPOINT ["/entrypoint.sh"]
CMD ["sleep", "infinity"]
