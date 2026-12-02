import csv,re,subprocess
from pathlib import Path
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from reportlab.platypus import SimpleDocTemplate,Paragraph,Spacer,Table,TableStyle,Image,PageBreak
from reportlab.lib.styles import getSampleStyleSheet
from reportlab.lib import colors
import tempfile
ROOT=Path(__file__).resolve().parent
# Replay a single measured instruction trace for each command, ensuring identical input.
def simulate(trace,n,policy):
    return int(subprocess.check_output([str(ROOT/'replay'),policy.lower(),str(n)],input='\n'.join(map(str,trace))+'\n',text=True))

def main():
    subprocess.run(["make", "replay"], cwd=ROOT, check=True)
    styles=getSampleStyleSheet(); story=[]; policies=['FIFO','LRU','Clock','LFU']
    with tempfile.TemporaryDirectory() as tmp:
        for i,cmd in enumerate([['/bin/true'],['/bin/echo','hello']]):
            out=subprocess.check_output([str(ROOT/'vmtrace'),'-v',*cmd],text=True)
            import os
            size=os.sysconf('SC_PAGE_SIZE')
            trace=[int(a,16)//size for a in re.findall(r'^\[\d+/\d+\] At: ([0-9a-f]+)',out,re.M)]
            assert trace
            rows=[]; prev=None
            for n in range(20,2001,20):
                vals=[simulate(trace,n,p) for p in policies]; rows.append([n,*vals])
                if len(rows)>=8 and len(set(vals))==1 and vals==prev: break
                prev=vals
            else: raise RuntimeError('No convergence')
            print(cmd,len(trace),len(set(trace)),rows)
            with open(ROOT/f'results-{i+1}.csv','w') as f:
                w=csv.writer(f);w.writerow(['Allocation',*policies]);w.writerows(rows)
            if i: story.append(PageBreak())
            story.extend([Paragraph('Page replacement statistics',styles['Title']),Paragraph('Command: '+' '.join(cmd),styles['Heading2']),Paragraph(f'Trace: {len(trace):,} instruction references on x86-64 Linux. Each policy replays the same measured trace. Allocation increases by 20 frames; convergence is confirmed at two successive allocations.',styles['BodyText']),Spacer(1,12)])
            t=Table([['Allocation',*policies],*rows],colWidths=[85]*5);t.setStyle(TableStyle([('BACKGROUND',(0,0),(-1,0),colors.HexColor('#24374b')),('TEXTCOLOR',(0,0),(-1,0),colors.white),('ROWBACKGROUNDS',(0,1),(-1,-1),[colors.whitesmoke,colors.white]),('ALIGN',(0,0),(-1,-1),'RIGHT')]));story.append(t)
            fig,ax=plt.subplots(figsize=(7,3));x=list(range(len(rows)))
            for j,p in enumerate(policies[:3]):ax.bar([k+(j-1)*.25 for k in x],[r[j+1] for r in rows],.25,label=p)
            ax.set_xticks(x,[r[0] for r in rows]);ax.set_xlabel('Allocated frames');ax.set_ylabel('Page faults');ax.legend();fig.tight_layout();path=f'{tmp}/{i}.png';fig.savefig(path,dpi=150);plt.close(fig)
            story.extend([Spacer(1,12),Image(path,width=425,height=182),Paragraph(f'Converged fault count: {rows[-1][1]}. LFU is omitted from the chart. Only instruction pages are measured; counts may vary on other systems.',styles['BodyText'])])
        SimpleDocTemplate(str(ROOT/'report.pdf')).build(story)
if __name__=='__main__':main()
