# SPDX-FileCopyrightText: Alliander N. V.
#
# SPDX-License-Identifier: Apache-2.0
ARG BASE_IMAGE=ubuntu:noble
FROM $BASE_IMAGE AS builder

ARG SRC_DIRECTORY
ENV ROS_DISTRO=jazzy

WORKDIR /$WORKDIR
COPY pyproject.toml /$WORKDIR/pyproject.toml
COPY uv.lock /$WORKDIR/uv.lock
RUN --mount=type=cache,id=uv-cache,target=/root/.cache/uv \
    uv sync --locked --no-build --no-install-project

WORKDIR $WORKDIR
COPY $SRC_DIRECTORY/pyproject.toml /$WORKDIR/pyproject.toml
RUN --mount=type=cache,id=uv-cache,target=/root/.cache/uv uv lock \
  && uv sync --frozen --no-build --group ros \
  && cat <<EOF >> /root/.bashrc
export PYTHONPATH="$(dirname $(dirname $(uv python find)))/lib/python3.12/site-packages:/usr/lib/python3/dist-packages:\$PYTHONPATH"
export PATH="$(dirname $(dirname $(uv python find)))/bin:\$PATH"
EOF

WORKDIR /$WORKDIR/ros
COPY $SRC_DIRECTORY/alliander_core/src/ /$WORKDIR/ros/src
COPY $SRC_DIRECTORY/alliander_vision/src/ /$WORKDIR/ros/src
RUN --mount=type=cache,id=apt-cache,target=/var/cache/apt,sharing=locked --mount=type=cache,id=apt-lists,target=/var/lib/apt,sharing=locked /"$WORKDIR"/rosdep_install.sh --build
RUN /"$WORKDIR"/colcon_build.sh

FROM ${BASE_IMAGE}
ENV ROS_DISTRO=jazzy
ENV PYTHONPATH="/alliander/.venv/lib/python3.12/site-packages:/usr/lib/python3/dist-packages"

COPY --from=builder /$WORKDIR/.venv /$WORKDIR/.venv

WORKDIR /$WORKDIR/ros
COPY --from=builder /$WORKDIR/ros /$WORKDIR/ros
RUN --mount=type=cache,id=apt-cache,target=/var/cache/apt,sharing=locked --mount=type=cache,id=apt-lists,target=/var/lib/apt,sharing=locked /"$WORKDIR"/rosdep_install.sh --exec


WORKDIR /$WORKDIR
RUN groupadd --system ros && \
    useradd --system --gid ros --groups dialout --create-home --shell /bin/bash ros && \
    echo 'source /opt/ros/jazzy/setup.bash' >> /home/ros/.bashrc && \
    echo 'source /alliander/ros/install/setup.bash' >> /home/ros/.bashrc && \
    chown -R ros:ros /alliander/ros
USER ros

ENTRYPOINT ["/entrypoint.sh"]
CMD ["sleep", "infinity"]
