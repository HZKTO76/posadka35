exec 9>/tmp/mem.lock; flock 9
cd /home/claude/assets/people; python3 export.py hero > /tmp/ex.log 2>&1; python3 tojson1.py hero >> /tmp/ex.log 2>&1; tail -3 /tmp/ex.log | cut -c1-300; flock -u 9
flock /tmp/mem.lock python3 /tmp/fst.py "n=hero&far=1" /home/claude/hp/o/far.jpg 520 600 5 "h.accM.visible=!1;look(0,.75,.02,27,-.03)" "look(.6,.75,.02,27,-.03)" "look(-.6,.75,.02,27,-.03)" "look(3.14,.8,.05,27,-.03)" "h.accM.visible=!0;look(-.3,2.6,.0,27,-.45)" 2>&1 | tail -2; echo ГОТОВО_EX
