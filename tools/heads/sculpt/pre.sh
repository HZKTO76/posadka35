cd /home/claude/hp; python3 pose.py $PWD/$1 $PWD/s6.npz 2>&1 | grep "Error"; python3 apply.py s6.npz 2>&1 | grep "Error"; python3 tiltap.py $2 $3 $4 $5
