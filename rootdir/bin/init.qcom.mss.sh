#!/vendor/bin/sh
#
# Start the modem (MSS) once its firmware is mounted and the remote storage
# service is up. The 6.18 MSS driver leaves auto_boot off, because the modem
# must not boot before rmt_storage can answer it, and expects userspace to
# start it through the remoteproc state attribute
# (Documentation/ABI/testing/sysfs-class-remoteproc).

fw=/vendor/firmware_mnt/image/mba.mbn
i=0
while [ ! -e "$fw" ] && [ "$i" -lt 60 ]; do
    sleep 1
    i=$((i + 1))
done
[ -e "$fw" ] || { log -t mss "no $fw; modem not started"; exit 1; }

for state in /sys/devices/platform/soc@0/4080000.remoteproc/remoteproc/remoteproc*/state; do
    [ -w "$state" ] || continue
    case "$(cat "$state")" in
    running) ;;
    *) echo start > "$state" || log -t mss "start failed for $state" ;;
    esac
    log -t mss "$state: $(cat "$state")"
done
