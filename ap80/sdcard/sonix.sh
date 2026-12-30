#!/bin/sh
# Starts Sonix Player from the SD card on the Hidizs AP80 Pro Max.  #
# Run by the boot menu entry SONIX (or TOOLS -> Run script -> sonix.sh).  #
# Every line ends with a # so the script still works with Windows line ends.  #
SD=/data/mnt/sd_0 #
LOG=$SD/sonix/sonix_log.txt #
#
# Runs from a copy in memory: a script on the card keeps the card busy, and  #
# sharing the card with a computer needs it unmounted.  #
RUN=/tmp/sonix-run.sh #
if [ "$0" != "$RUN" ]; then #
	cp "$0" "$RUN" 2>/dev/null && exec /bin/sh "$RUN" #
else #
	export SONIX_CAN_SHARE=1 #
fi #
#
SHARE=/tmp/sonix-usb-share #
SHARELOG=/tmp/sonix-share.log #
GADGET=/sys/kernel/config/usb_gadget/android0 #
LUN=$GADGET/functions/mass_storage.0/lun.0/file #
#
say() { echo "$(date) $*" >> $SHARELOG; } #
mounted() { grep -q "^$DEV " /proc/mounts; } #
# a cable with power, or a computer that talks to the player  #
cable_in() { #
	cat /sys/class/power_supply/usb/online /sys/class/power_supply/mp2731-charger/online 2>/dev/null | grep -q 1 && return 0 #
	grep -qi '^configured' /sys/class/udc/*/state 2>/dev/null #
} #
#
# Hands the card in $DEV to the computer and waits for it to come back.  #
# Sets RESULT: ejected, unplugged or failed.  #
share_card() { #
	RESULT=failed #
	n=0 #
	while mounted && [ $n -lt 8 ]; do #
		for m in $(grep "^$DEV " /proc/mounts | cut -d ' ' -f 2); do #
			umount "$m" 2>> $SHARELOG #
		done #
		mounted && sleep 1 #
		n=$((n + 1)) #
	done #
	if mounted; then #
		say "the card is in use, not shared" #
		ls -l /proc/[0-9]*/fd /proc/[0-9]*/cwd /proc/[0-9]*/exe 2>/dev/null | grep sd_0 >> $SHARELOG #
		return #
	fi #
	UDC=$(ls /sys/class/udc | head -n 1) #
	# off the bus and on again with the card in, like a new plug-in  #
	echo "" > $GADGET/UDC #
	if echo "$DEV" > $LUN; then #
		say "card shared" #
		sleep 1 #
		echo "$UDC" > $GADGET/UDC #
		gone=0 #
		RESULT=unplugged #
		while [ $gone -lt 3 ]; do #
			sleep 1 #
			if [ -z "$(cat $LUN)" ]; then #
				RESULT=ejected #
				break #
			fi #
			if cable_in; then gone=0; else gone=$((gone + 1)); fi #
		done #
		say "card back: $RESULT" #
		echo "" > $GADGET/UDC #
		echo "" > $LUN #
	else #
		say "the card could not be offered" #
	fi #
	sync #
	echo "$UDC" > $GADGET/UDC #
} #
#
n=0 #
while [ -n "$DEV" ] || [ $n -eq 0 ]; do #
	n=1 #
	if [ -n "$DEV" ]; then #
		share_card #
		export SONIX_SHARE_RESULT=$RESULT #
		t=0 #
		while ! mounted && [ $t -lt 15 ]; do #
			mkdir -p $SD #
			mount "$DEV" $SD 2>> $SHARELOG || sleep 1 #
			t=$((t + 1)) #
		done #
		mounted || { say "the card did not come back"; exit 1; } #
		DEV= #
	fi #
	# the logs of the run before are kept, one back  #
	mv -f $LOG $SD/sonix/sonix_log.prev.txt 2>/dev/null #
	mv -f $SD/sonix/sonix_player.log $SD/sonix/sonix_player.prev.log 2>/dev/null #
	echo "start $(date)" > $LOG #
	if [ -f $SHARELOG ]; then #
		cat $SHARELOG >> $LOG #
		rm -f $SHARELOG #
	fi #
	/usr/bin/bt_suspend >> $LOG 2>&1 #
	killall bluealsa bt-agent bluetoothd >> $LOG 2>&1 #
	ulimit -s 1024 #
	export MALLOC_ARENA_MAX=1 #
	# Sonix's own log, written on every start.  #
	export SONIX_LOG=$SD/sonix/sonix_player.log #
	chmod +x $SD/sonix/sonix_player 2>/dev/null #
	cd /tmp #
	rm -f $SHARE #
	$SD/sonix/sonix_player >> $LOG 2>&1 #
	code=$? #
	echo "sonix exited with code $code" >> $LOG #
	sync #
	# 75: Sonix asks for the card to be shared with a computer  #
	if [ $code -eq 75 ] && [ -f $SHARE ]; then #
		DEV=$(cat $SHARE) #
	fi #
done #
exit 0 #
