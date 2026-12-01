import numpy as np, sys, json
from scipy.signal import butter, sosfilt
sr=44100
def load(p):
    return np.fromfile(p,dtype=np.float32).reshape(-1,2).astype(np.float64)
def metrics(x):
    L,R=x[:,0],x[:,1]; M=(L+R)/2
    M=M/ (np.sqrt(np.mean(M**2))+1e-12)*0.1
    # transjenty: szczyt 1 ms vs RMS 50 ms
    b1=int(.001*sr); b50=int(.05*sr)
    n=len(M)//b50*b50; m=M[:n]
    pk=np.abs(m).reshape(-1,b50).max(1); rms=np.sqrt((m**2).reshape(-1,b50).mean(1))
    ok=rms>np.percentile(rms,20)
    stcrest=20*np.log10(pk[ok]/rms[ok])
    # ile energii w szybkich zmianach obwiedni (atak): roznica RMS 5 ms
    b5=int(.005*sr); n5=len(M)//b5*b5; e=np.sqrt((M[:n5]**2).reshape(-1,b5).mean(1))+1e-9
    de=20*np.log10(e[1:]/e[:-1]); attack=np.percentile(de,99)
    # szum: pasmo 6-12 kHz, najcichsze 5% blokow 100 ms vs mediana
    sos=butter(4,[6000,12000],'bandpass',fs=sr,output='sos'); h=sosfilt(sos,M)
    b100=int(.1*sr); nh=len(h)//b100*b100; eh=np.sqrt((h[:nh]**2).reshape(-1,b100).mean(1))+1e-12
    noise=20*np.log10(np.percentile(eh,5)/np.median(eh))
    # gestosc harmonicznych (brud): plaskosc widma 1-6 kHz (mediana z ramek)
    N=4096; f=np.fft.rfftfreq(N,1/sr); band=(f>1000)&(f<6000); fl=[]
    for s in range(0,len(M)-N,N*8):
        P=np.abs(np.fft.rfft(M[s:s+N]*np.hanning(N)))[band]**2+1e-20
        fl.append(np.exp(np.mean(np.log(P)))/np.mean(P))
    flat=10*np.log10(np.median(fl))
    # dynamika pasm: LRA dolu (<150) i srodka (1-4k)
    def lra(lo,hi):
        s=butter(4,[lo,hi],'bandpass',fs=sr,output='sos'); y=sosfilt(s,M); b=int(.4*sr); k=len(y)//b*b
        v=np.sqrt((y[:k]**2).reshape(-1,b).mean(1)); v=v[v>1e-5]; d=20*np.log10(v); return np.percentile(d,95)-np.percentile(d,10)
    return dict(stcrest=float(np.median(stcrest)),attack=float(attack),noise=float(noise),flat=float(flat),lraLow=float(lra(40,150)),lraMid=float(lra(1000,4000)))
if __name__=="__main__":
    out={}
    for p in sys.argv[1:]:
        r=metrics(load(p)); out[p]=r
        print(f"{p.split('/')[-1]:28s} krest50ms {r['stcrest']:5.1f}  atak {r['attack']:5.1f}  szum {r['noise']:6.1f}  plaskosc {r['flat']:6.1f}  LRAdol {r['lraLow']:4.1f}  LRAsrodek {r['lraMid']:4.1f}")
