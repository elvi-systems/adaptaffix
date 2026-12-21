"""Train the affix classifier and small cross-attention reranker. CPU only."""
import argparse
from pathlib import Path
import numpy as np
import torch
from torch import nn

class Reranker(nn.Module):
    def __init__(self):
        super().__init__()
        self.emb=nn.Embedding(2048,16)
        self.pos=nn.Parameter(torch.randn(7,16)*0.1)
        self.query=nn.Parameter(torch.randn(16)*0.3)
        self.key=nn.Linear(16,16,bias=False)
        self.val=nn.Linear(16,16,bias=False)
        self.ff=nn.Sequential(nn.Linear(40,16),nn.ReLU(),nn.Linear(16,1))
    def forward(self,x,ids):
        h=self.emb(ids)+self.pos
        a=(self.key(h)@self.query/4).softmax(1)
        pool=self.query+self.val((h*a.unsqueeze(-1)).sum(1))
        return self.ff(torch.cat([x,pool],1)).flatten()

def main():
    arg=argparse.ArgumentParser()
    arg.add_argument('output',type=Path)
    arg.add_argument('samples',type=Path,nargs='+')
    arg.add_argument('--epochs',type=int,default=10)
    args=arg.parse_args()
    torch.manual_seed(281)
    torch.set_num_threads(2)
    torch.use_deterministic_algorithms(True)
    rows=[]
    for path in args.samples:
        data=np.loadtxt(path,dtype=np.float32,ndmin=2)
        if data.shape[1]!=32 or not np.isfinite(data).all():raise ValueError(path)
        print(path.name,len(data),int(data[:,0].sum()),flush=True)
        rows.append(data)
    data=torch.from_numpy(np.concatenate(rows))
    y,x,ids=data[:,0],data[:,1:25],data[:,25:].long()
    if y.sum()<=0 or y.sum()==len(y):raise ValueError('need positive and negative candidates')
    aff=nn.Sequential(nn.Linear(24,16),nn.ReLU(),nn.Linear(16,1))
    trans=Reranker()
    opt=torch.optim.AdamW(list(aff.parameters())+list(trans.parameters()),lr=.006)
    loss_fn=nn.BCEWithLogitsLoss()
    for epoch in range(args.epochs):
        losses=torch.zeros(2)
        for idx in torch.randperm(len(x)).split(1024):
            pred=aff(x[idx]).flatten()
            z=trans(x[idx],ids[idx])
            loss=torch.stack((loss_fn(pred,y[idx]),loss_fn(z,y[idx])))
            opt.zero_grad()
            loss.sum().backward()
            opt.step()
            losses+=loss.detach()*len(idx)
        print('epoch',epoch+1,'losses',*(losses/len(y)).tolist(),flush=True)
    with args.output.open('wb') as f:
        f.write(b'AAF2')
        for t in [*aff.parameters(),trans.emb.weight,trans.pos,trans.query,
                  trans.key.weight,trans.val.weight,*trans.ff.parameters()]:
            f.write(t.detach().numpy().astype('<f4').tobytes())
    print('parameters',sum(p.numel() for p in aff.parameters()),sum(p.numel() for p in trans.parameters()))
    with torch.no_grad():
        np.savetxt(str(args.output)+'.parity',torch.cat((data[:128,1:],aff(x[:128]),trans(x[:128],ids[:128])[:,None]),dim=1).numpy())
if __name__=='__main__':main()
