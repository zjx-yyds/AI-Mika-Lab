"""Conservative timing and timer-setup check for this XC8 target and build."""
import re
def check(asm,mem):
    code=bytes(mem.get(i,255) for i in range(0x20000))
    setup='d46a 420e d56e c70e d36e d26a 0e01 c59b bd8b 800e d46e f28c f28e'
    if code.count(bytes.fromhex(setup))!=1:
        raise ValueError('Review compiled Timer0 initialization')
    count=0
    allowed=set('bsf bcf movff movlb btfss btfsc bra movlw call incf xorwf retfie movwf movf clrf return infsnz subwf subwfb decf iorwf addwf addwfc bnz'.split())
    dest=re.search(r'^([\da-f]+) <_sample_tick>:',asm,re.M)[1]
    for fn in ('timer_irq','sample_tick'):
        section=asm.split('<_'+fn+'>:',1)[1].strip().split('\n\n',1)[0]
        for line in section.splitlines():
            if not line.strip():continue
            at,raw,op,*args=line.split()
            ins=line.split('\t')[1].strip()
            if ins not in allowed:raise ValueError(line)
            location=int(at[:-1],16)
            emitted=bytes.fromhex(line.split('\t')[0].split(':')[1].strip())
            if emitted!=code[location:location+len(emitted)]:raise ValueError('HEX/ELF mismatch')
            if ins in ('bra','bnz') and int(args[-1],16)<=location:raise ValueError('Loop: '+line)
            if ins=='call' and (fn!='timer_irq' or int(args[-1],16)!=int(dest,16)):
                raise ValueError('Call: '+line)
            count+=1
    # Count even mutually exclusive instructions at 3 cycles apiece, plus entry margin.
    bound=count*3+16
    if bound>=800:raise ValueError('ISR too long')
    print('PASS timer register sequence / ISR, conservative estimate:',bound,'of 800 instruction cycles')
    return bound
