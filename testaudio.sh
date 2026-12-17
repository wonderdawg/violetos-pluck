set -e
clang -O2 soundtest.c -o soundtest
./soundtest > notes.raw
python3 - <<'PY'
import numpy as np,wave
a=np.fromfile('notes.raw','<i2').reshape(3,4,-1)
c=np.zeros((3,95000))
for i in range(4):c[:,3120*i:3120*i+72000]+=a[:,i]
print(c.max(),c.min(),np.sqrt(np.mean(c*c)))
freq=np.argmax(abs(np.fft.rfft(a,n=96000)),axis=2)/2
print(freq)
assert np.allclose(freq,np.array([[392,261.63,329.63,523.25],[440,261.63,349.23,440],[392,293.66,392,493.88]]),atol=.7)
assert np.max(abs(c))<32767
with wave.open('Pluck-chords.wav','wb') as f:
 f.setparams((1,2,48000,0,'NONE','')); f.writeframes(c.astype('<i2').tobytes())
PY
