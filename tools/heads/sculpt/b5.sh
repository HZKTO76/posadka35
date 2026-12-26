# голова с наклоном: $1 форма, $2 префикс, $3 градусы, $4 сила лепки
exec 9>/tmp/mem.lock; flock 9
bash /tmp/pre.sh s11.npz 7 .6 1.12 .05 || exit 1; cd /home/claude/hp
python3 tex3.py; cd /home/claude/assets/people; DUMP=1 python3 cinebake.py hero > /tmp/ch.log 2>&1; tail -1 /tmp/ch.log; grep Error /tmp/ch.log; flock -u 9; bash /tmp/gm.sh $2_g.jpg; bash /tmp/cz.sh $2_c.jpg; echo ГОТОВО_B4
ERRJ=/home/claude/hp/s12.json flock /tmp/mem.lock python3 /home/claude/hp/sheet.py $2_s > /dev/null 2>&1; echo ЛИСТЫ
