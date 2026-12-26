import sys,os,time;sys.argv=['x','/tmp/p.npz'];os.environ['WARM']='s4.npz'
src=open('solve.py').read().replace("if __name__=='__main__':","if 0:");exec(src)
from torch.profiler import profile,ProfilerActivity
t=time.time();l,_,_=loss(0,0);print('вперёд',time.time()-t);t=time.time();l.backward();print('назад',time.time()-t)
with profile(activities=[ProfilerActivity.CPU]) as pr:l,_,_=loss(0,0);l.backward()
print(pr.key_averages().table(sort_by='self_cpu_time_total',row_limit=9,max_name_column_width=40))
