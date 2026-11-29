#!/usr/bin/env bash
set -euo pipefail

code_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
image=${MONOSLAM_IMAGE:-slam-v-slam-lab/monoslam:ubuntu24.04}
command=${1:-help}
if (($#)); then shift; fi

case "$command" in
    build)
        exec docker build --file "$code_dir/containers/Dockerfile.marcromani" \
            --tag "$image" "$@" "$code_dir/github_marcromani_MonoSLAM"
        ;;
    self-test)
        exec docker run --rm --init "$image" monoslam-self-test
        ;;
    calibration|monoslam) ;;
    *)
        echo "Usage: bash docker-monoslam.sh {build|self-test|calibration|monoslam} [arguments]"
        exit 0
        ;;
esac

headless=false
video=false
camera=0
previous=
for argument in "$@"; do
    case "$previous" in
        --camera) camera=$argument; video=false ;;
        --video) video=true ;;
    esac
    case "$argument" in
        --headless) headless=true ;;
        -h|--help) exec docker run --rm "$image" "$command" --help ;;
    esac
    previous=$argument
done

args=(run --rm --init --user "$(id -u):$(id -g)"
      --mount "type=bind,src=$PWD,dst=/work" --workdir /work)

if ! $video; then
    if [[ $(uname -s) != Linux ]]; then
        echo "USB camera passthrough requires Docker Engine on Linux. Use --video PATH --headless here." >&2
        exit 1
    fi
    device=$camera
    if [[ $camera =~ ^[0-9]+$ ]]; then device="/dev/video$camera"; fi
    if [[ ! -c $device ]]; then
        echo "Camera device not found: $device. Check v4l2-ctl --list-devices." >&2
        exit 1
    fi
    args+=(--device "$device:$device" --group-add "$(stat -c '%g' "$device")")
fi

auth_dir=
cleanup() {
    if [[ -n $auth_dir ]]; then rm -rf -- "$auth_dir"; fi
}
trap cleanup EXIT

if ! $headless; then
    if [[ $(uname -s) != Linux || -z ${DISPLAY:-} || ! -d /tmp/.X11-unix ]]; then
        echo "GUI requires a local Linux X11/XWayland desktop. For recorded data use --headless." >&2
        exit 1
    fi
    if ! command -v xauth >/dev/null; then
        echo "Install xauth on the host: sudo apt install xauth" >&2
        exit 1
    fi
    auth_dir=$(mktemp -d)
    touch "$auth_dir/Xauthority"
    xauth nlist "$DISPLAY" | sed 's/^..../ffff/' | xauth -f "$auth_dir/Xauthority" nmerge -
    if [[ ! -s $auth_dir/Xauthority ]]; then
        echo "No X11 authentication cookie for DISPLAY=$DISPLAY. Run from the desktop session." >&2
        exit 1
    fi
    args+=(--env "DISPLAY=$DISPLAY" --env XAUTHORITY=/tmp/monoslam.xauth
           --mount type=bind,src=/tmp/.X11-unix,dst=/tmp/.X11-unix,readonly
           --mount "type=bind,src=$auth_dir/Xauthority,dst=/tmp/monoslam.xauth,readonly")
fi

docker "${args[@]}" "$image" "$command" "$@"
