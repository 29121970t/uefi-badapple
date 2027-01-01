#!/usr/bin/env bash
SCRIPT_DIR=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )
FIRMWARE_DIR=$SCRIPT_DIR/../firmware/
BUILD_DIR=$SCRIPT_DIR/../

qemu-system-x86_64 -accel kvm \
  -drive if=pflash,format=raw,readonly=on,file=$FIRMWARE_DIR/OVMF_CODE.4m.fd \
  -drive if=pflash,format=raw,file=$FIRMWARE_DIR/OVMF_VARS.4m.fd \
  -hda fat:rw:$BUILD_DIR
