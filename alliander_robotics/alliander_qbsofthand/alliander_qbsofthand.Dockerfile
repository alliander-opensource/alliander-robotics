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

# Clone the qbrobotics SoftHand Industry ROS repository and copy the required libraries and headers.
WORKDIR /$WORKDIR/external
RUN git clone --depth 1 --branch production-humble https://bitbucket.org/qbrobotics/qbshin-ros.git qbshin-ros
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

# Install Python dependencies:
WORKDIR /$WORKDIR
COPY $SRC_DIRECTORY/pyproject.toml /$WORKDIR/pyproject.toml
COPY $SRC_DIRECTORY/uv.lock /$WORKDIR/uv.lock
RUN --mount=type=cache,id=uv-cache,target=/root/.cache/uv \
    uv sync --locked --no-build --no-install-project

##############################
# Runtime stage
##############################

FROM ${BASE_IMAGE}
ENV ROS_DISTRO=jazzy

# Copy the Python environment from the builder.
COPY --from=builder /$WORKDIR/.venv /$WORKDIR/.venv

WORKDIR /$WORKDIR/ros
COPY --from=builder /$WORKDIR/ros /$WORKDIR/ros
RUN --mount=type=cache,id=apt-cache,target=/var/cache/apt,sharing=locked --mount=type=cache,id=apt-lists,target=/var/lib/apt,sharing=locked /"$WORKDIR"/rosdep_install.sh --exec

# Configure the Python environment for all runtime processes.
ENV VIRTUAL_ENV=/$WORKDIR/.venv
ENV PATH="$VIRTUAL_ENV/bin:$PATH"
ENV PYTHONPATH="$VIRTUAL_ENV/lib/python3.12/site-packages:$PYTHONPATH"

# Finalize
RUN groupadd --system ros && \
    useradd --system --gid ros --groups dialout --create-home --shell /bin/bash ros && \
    echo 'source /opt/ros/jazzy/setup.bash' >> /home/ros/.bashrc && \
    echo 'source /alliander/ros/install/setup.bash' >> /home/ros/.bashrc && \
    chown -R ros:ros /alliander/ros
USER ros

ENTRYPOINT ["/entrypoint.sh"]
CMD ["sleep", "infinity"]
