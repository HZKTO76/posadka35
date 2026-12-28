"""UE patrol corner handling. From unreal/ after RestoreData. See PatrolBends.md."""
import argparse
import csv
import os
from pathlib import Path
import subprocess
import tempfile

from TrafficCornerPlot import draw

DATA = Path('Content/PosadkaData')
BASE = 'd9760a665bf417cbd74cb2bbababb032f13e16b9'
FREQUENCIES = (30,60,120)


def check(ok, message):
    if not ok:
        raise ValueError(message)


def capture(folder, before):
    folder.mkdir(exist_ok=True, parents=True)
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        if before:
            # Only the pursuit header differs. Pin its quoted dependency on
            # Roadblock's side too, including in the reverse-manoeuvre test.
            for header in ('PosadkaPursuit.h','PosadkaRoadblock.h','PosadkaTraffic.h',
                           'PosadkaDispatch.h','PosadkaSignal.h'):
                blob = subprocess.check_output(['git','show',BASE+':unreal/Source/Posadka35/'+header])
                (root/header).write_bytes(blob)
        for test in ('PatrolReverse','PatrolEntry','PatrolMeet','TrafficCorners','NorthTraffic'):
            exe = root/(test+'.exe')
            subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-O3','-Wall','-Wextra','-Werror',
                            '-Wshadow','-pedantic','-I'+tmp,'-ISource/Posadka35','-ISource/PosadkaBake/Private',
                            'Tests/'+test+'.cpp','-o',exe],check=True)

            def run(name,*args):
                with (folder/(name+'.csv')).open('wb') as stream:
                    status = subprocess.run([exe,*args],stdout=stream).returncode
                # The previous code fails the pass-within-20-seconds check.
                if status and not (test=='PatrolMeet' and before and status==1):
                    raise RuntimeError(test+' '+str(status))

            if test=='PatrolEntry':
                run('Entry',*(['--before'] if before else []))
            elif test=='PatrolReverse':
                run('Reverse')
            elif test=='NorthTraffic':
                run('North',DATA/'runtime/traffic.bin',*(['--before'] if before else []))
            elif test=='PatrolMeet':
                for hz in FREQUENCIES:
                    run('Meet'+str(hz),DATA/'runtime/traffic.bin',str(hz))
            else:
                for hz in FREQUENCIES:
                    run('Corners'+str(hz),DATA,str(hz))
                run('Example',DATA,'60','5','1394.5',folder/'Trace.csv')


def rows(root,name,n):
    with (root/(name+'.csv')).open(encoding='utf-8') as stream:
        values = list(csv.DictReader(stream))
    check(len(values)==n,name+' incomplete')
    return values


def events(data,key):
    return sum(float(row[key])>0 for row in data)


def minimum(data,key):
    return min(float(row[key]) for row in data)


def maximum(data,key):
    return max(float(row[key]) for row in data)


def summarize(folder,before):
    out = []
    stage = 'Before' if before else 'After'
    for hz in FREQUENCIES:
        all_rows = rows(folder,'Corners'+str(hz),992)
        patrol = [r for r in all_rows if r['model']!='4']
        check(len(patrol)==744 and all(r['status']=='ok' and int(r['samples'])>0 for r in patrol),'passage')
        check(len(set((r['path'],r['station_m']) for r in patrol))==31,'corner count')
        meet = rows(folder,'Meet'+str(hz),180)
        info = dict(stage=stage,hz=hz,runs=len(patrol),outside_wheel=events(patrol,'off_wheel'),
                    outside_body=events(patrol,'off_body'),outside_center=events(patrol,'off_center'),
                    into_opposing=events(patrol,'opp_body'),contacts=events(patrol,'contacts'),
                    max_error_m=maximum(patrol,'max_error_m'),max_cut_m=maximum(patrol,'cut_m'),
                    potential_overlap=sum(float(r['gap_m'])<0 for r in patrol),
                    pairs=sum(1281*int(r['samples']) for r in patrol),min_static_gap_m=minimum(patrol,'gap_m'),
                    meet=len(meet),timeout=len(meet)-events(meet,'finish_s'),min_gap_m=minimum(meet,'gap_m'),
                    max_time_s=maximum(meet,'finish_s'),both_stop=events(meet,'both_stop_s'),
                    either_stop=events(meet,'either_stop_s'),max_stop_s=maximum(meet,'either_stop_s'))
        if not before:
            for key in ('outside_wheel','outside_body','outside_center','into_opposing',
                        'contacts','potential_overlap','timeout','both_stop'):
                check(info[key]==0,key+' regression at '+str(hz))
            check(info['max_error_m']<.65 and info['min_static_gap_m']>.05,'lane tracking')
            check(info['min_gap_m']>.1 and info['max_time_s']<10 and
                  all(not events(meet,k) for k in ('touch','path_changed','reverse')),'oncoming encounter')
        out.append(info)
    entry = [r for r in rows(folder,'Entry',702) if int(r['turn'])]
    print(stage,'entry turns',len(entry),'outside',sum(float(r['edge_margin_m'])<0 for r in entry),
          'across',sum(float(r['axis_margin_m'])<0 for r in entry),'max error',maximum(entry,'lane_error_m'))
    check(len(entry)==648,'missing entry checks')
    check(len(rows(folder,'Reverse',54))==54,'reverse')
    north = [r for r in rows(folder,'North',42) if r['actor']=='patrol']
    print(stage,'D1 patrol edge margin',minimum(north,'edge_margin_m'))
    if not before:
        check(minimum(entry,'axis_margin_m')>0 and minimum(entry,'edge_margin_m')>0,'entry overrun')
        check(len(north)==18 and minimum(north,'edge_margin_m')>.1 and not events(north,'overlaps'),'D1')
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path,nargs='?',default=Path('Saved/PatrolChecks'))
    parser.add_argument('--compare',action='store_true',help='also build the baseline from Git')
    parser.add_argument('--reuse',action='store_true',help='summarize existing CSV files')
    args = parser.parse_args()
    out = []
    for before in ([True,False] if args.compare else [False]):
        root = args.folder/('Before' if before else 'After')
        if not args.reuse:
            capture(root,before)
        out.extend(summarize(root,before))
    with (args.folder/'Summary.csv').open('w',encoding='utf-8',newline='') as stream:
        writer = csv.DictWriter(stream,fieldnames=list(out[0]),lineterminator='\n')
        writer.writeheader()
        writer.writerows(out)
    if args.compare:
        old,new = args.folder/'Before',args.folder/'After'
        for file in ('Corners30','Corners60','Corners120','Entry'):
            def control(root):
                return [r for r in rows(root,file,702 if file=='Entry' else 992)
                        if r.get('turn')=='0' or r['model']=='4']
            check(control(old)==control(new),'changed straight or civil run '+file)
        draw(old/'Trace.csv',old/'Corners60.csv',new/'Trace.csv',new/'Corners60.csv',args.folder/'Corner.png')
    print('Patrol bends checks passed outside UE')


if __name__=='__main__':
    main()
