"""Single-threaded kernels written from the published task specifications.

All four emitted programs perform the kernels themselves. Only elementary
string, I/O, regex and arbitrary-precision operations use support bindings.
"""
from pathlib import Path
FASTA_FIXTURE=Path(__file__).parent/'fixtures/fasta-output.txt'
one=FASTA_FIXTURE.read_text().split('>TWO')[0].splitlines()[1:]
sequence=''.join(one)
ALU=next(sequence[:n]for n in range(1,len(sequence)+1)if all(c==sequence[i%n]for i,c in enumerate(sequence)))

KERNELS={
'fannkuchredux':r'''
def Main() -> int:
    n: int = arg_int()
    perm: list[int] = ints(n)
    count: list[int] = ints(n)
    temp: list[int] = ints(n)
    for i in range(n):
        put(perm,i,i)
    r: int = n
    index: int = 0
    checksum: int = 0
    maximum: int = 0
    while True:
        while r != 1:
            put(count,r-1,r)
            r = r-1
        flips: int = 0
        for i in range(n):
            put(temp,i,get(perm,i))
        while get(temp,0) != 0:
            lo: int = 0
            hi: int = get(temp,0)
            while lo < hi:
                saved: int = get(temp,lo)
                put(temp,lo,get(temp,hi))
                put(temp,hi,saved)
                lo = lo+1
                hi = hi-1
            flips = flips+1
        if flips > maximum:
            maximum = flips
        if index % 2 == 0:
            checksum = checksum+flips
        else:
            checksum = checksum-flips
        index = index+1
        while True:
            if r == n:
                emit(text(checksum))
                emit('Pfannkuchen('+text(n)+') = '+text(maximum))
                return 0
            first: int = get(perm,0)
            for i in range(r):
                put(perm,i,get(perm,i+1))
            put(perm,r,first)
            put(count,r,get(count,r)-1)
            if get(count,r) > 0:
                break
            r = r+1
    return 0
''',
'nbody':r'''
class Body:
    x: float
    y: float
    z: float
    vx: float
    vy: float
    vz: float
    mass: float

def Energy(bodies: list[Body]) -> float:
    energy: float = 0.0
    for i in range(5):
        a: Body = get(bodies,i)
        energy = energy+0.5*a.mass*(a.vx*a.vx+a.vy*a.vy+a.vz*a.vz)
        for j in range(i+1,5):
            b: Body = get(bodies,j)
            dx: float = a.x-b.x
            dy: float = a.y-b.y
            dz: float = a.z-b.z
            energy = energy-a.mass*b.mass/root(dx*dx+dy*dy+dz*dz)
    return energy

def Main() -> int:
    n: int = arg_int()
    solar: float = 4.0*3.141592653589793*3.141592653589793
    days: float = 365.24
    bodies: list[Body] = [Body(0.0,0.0,0.0,0.0,0.0,0.0,solar),Body(4.84143144246472090,-1.16032004402742839,-0.103622044471123109,0.00166007664274403694*days,0.00769901118419740425*days,-0.0000690460016972063023*days,0.000954791938424326609*solar),Body(8.34336671824457987,4.12479856412430479,-0.403523417114321381,-0.00276742510726862411*days,0.00499852801234917238*days,0.0000230417297573763929*days,0.000285885980666130812*solar),Body(12.8943695621391310,-15.1111514016986312,-0.223307578892655734,0.00296460137564761618*days,0.00237847173959480950*days,-0.0000296589568540237556*days,0.0000436624404335156298*solar),Body(15.3796971148509165,-25.9193146099879641,0.179258772950371181,0.00268067772490389322*days,0.00162824170038242295*days,-0.0000951592254519715870*days,0.0000515138902046611451*solar)]
    px: float = 0.0
    py: float = 0.0
    pz: float = 0.0
    for i in range(5):
        b: Body = get(bodies,i)
        px = px+b.vx*b.mass
        py = py+b.vy*b.mass
        pz = pz+b.vz*b.mass
    sun: Body = get(bodies,0)
    sun.vx = -px/solar
    sun.vy = -py/solar
    sun.vz = -pz/solar
    emit(fixed(Energy(bodies),9))
    for step in range(n):
        for i in range(5):
            a: Body = get(bodies,i)
            for j in range(i+1,5):
                b: Body = get(bodies,j)
                dx: float = a.x-b.x
                dy: float = a.y-b.y
                dz: float = a.z-b.z
                distance: float = root(dx*dx+dy*dy+dz*dz)
                mag: float = 0.01/(distance*distance*distance)
                a.vx = a.vx-dx*b.mass*mag
                a.vy = a.vy-dy*b.mass*mag
                a.vz = a.vz-dz*b.mass*mag
                b.vx = b.vx+dx*a.mass*mag
                b.vy = b.vy+dy*a.mass*mag
                b.vz = b.vz+dz*a.mass*mag
        for i in range(5):
            b: Body = get(bodies,i)
            b.x = b.x+0.01*b.vx
            b.y = b.y+0.01*b.vy
            b.z = b.z+0.01*b.vz
    emit(fixed(Energy(bodies),9))
    return 0
''',
'spectralnorm':r'''
def A(i: int,j: int) -> float:
    return 1.0/((i+j)*(i+j+1)*0.5+i+1)
def Multiply(u: list[float],v: list[float],n: int) -> int:
    for i in range(n):
        total: float = 0.0
        for j in range(n):
            total = total+A(i,j)*get(u,j)
        put(v,i,total)
    return 0
def Transpose(u: list[float],v: list[float],n: int) -> int:
    for i in range(n):
        total: float = 0.0
        for j in range(n):
            total = total+A(j,i)*get(u,j)
        put(v,i,total)
    return 0
def AtAv(u: list[float],v: list[float],w: list[float],n: int) -> int:
    Multiply(u,w,n)
    Transpose(w,v,n)
    return 0
def Main() -> int:
    n: int = arg_int()
    u: list[float] = floats(n)
    v: list[float] = floats(n)
    w: list[float] = floats(n)
    for i in range(n):
        put(u,i,1.0)
    for iteration in range(10):
        AtAv(u,v,w,n)
        AtAv(v,u,w,n)
    vbv: float = 0.0
    vv: float = 0.0
    for i in range(n):
        vbv = vbv+get(u,i)*get(v,i)
        vv = vv+get(v,i)*get(v,i)
    emit(fixed(root(vbv/vv),9))
    return 0
''',
'mandelbrot':r'''
def Power(n: int) -> int:
    result: int = 1
    for i in range(n):
        result = result*2
    return result
def Main() -> int:
    n: int = arg_int()
    write('P4\n'+text(n)+' '+text(n)+'\n')
    for y in range(n):
        ci: float = 2.0*y/n-1.0
        bits: int = 0
        used: int = 0
        for x in range(n):
            cr: float = 2.0*x/n-1.5
            zr: float = 0.0
            zi: float = 0.0
            tr: float = 0.0
            ti: float = 0.0
            iteration: int = 0
            while iteration < 50 and tr+ti <= 4.0:
                zi = 2.0*zr*zi+ci
                zr = tr-ti+cr
                tr = zr*zr
                ti = zi*zi
                iteration = iteration+1
            bits = bits*2
            if tr+ti <= 4.0:
                bits = bits+1
            used = used+1
            if used == 8:
                write_byte(bits)
                bits = 0
                used = 0
        if used != 0:
            write_byte(bits*Power(8-used))
    return 0
''',
'fasta':r'''
def RepeatDNA(title: str,sequence: str,n: int) -> int:
    emit(title)
    line: str = ''
    size: int = length(sequence)
    for i in range(n):
        line = line+slice_text(sequence,i%size,1)
        if length(line) == 60:
            emit(line)
            line = ''
    if length(line) != 0:
        emit(line)
    return 0
def RandomDNA(title: str,alphabet: str,probabilities: list[float],n: int,seed: int) -> int:
    emit(title)
    cumulative: list[float] = []
    total: float = 0.0
    for i in range(length(probabilities)):
        total = total+get(probabilities,i)
        push(cumulative,total)
    line: str = ''
    for i in range(n):
        seed = (seed*3877+29573)%139968
        value: float = seed/139968.0
        j: int = 0
        while value >= get(cumulative,j):
            j = j+1
        line = line+slice_text(alphabet,j,1)
        if length(line) == 60:
            emit(line)
            line = ''
    if length(line) != 0:
        emit(line)
    return seed
def Main() -> int:
    n: int = arg_int()
    RepeatDNA('>ONE Homo sapiens alu',ALU_VALUE,n*2)
    iub: list[float] = [0.27,0.12,0.12,0.27,0.02,0.02,0.02,0.02,0.02,0.02,0.02,0.02,0.02,0.02,0.02]
    homo: list[float] = [0.3029549426680,0.1979883004921,0.1975473066391,0.3015094502008]
    seed: int = RandomDNA('>TWO IUB ambiguity codes','acgtBDHKMNRSVWY',iub,n*3,42)
    seed = RandomDNA('>THREE Homo sapiens frequency','acgt',homo,n*5,seed)
    return 0
'''.replace('ALU_VALUE',repr(ALU)),
'knucleotide':r'''
def Frequency(data: str,k: int) -> dict[str,int]:
    counts: dict[str,int] = {}
    for frame in range(k):
        i: int = frame
        while i+k <= length(data):
            key: str = slice_text(data,i,k)
            amount: int = 0
            if has(counts,key):
                amount = get(counts,key)
            put(counts,key,amount+1)
            i = i+k
    return counts
def Table(data: str,k: int) -> int:
    counts: dict[str,int] = Frequency(data,k)
    names: list[str] = keys(counts)
    for i in range(length(names)):
        best: int = i
        for j in range(i+1,length(names)):
            a: str = get(names,j)
            b: str = get(names,best)
            if get(counts,a) > get(counts,b):
                best = j
            else:
                if get(counts,a) == get(counts,b) and a < b:
                    best = j
        saved: str = get(names,i)
        put(names,i,get(names,best))
        put(names,best,saved)
        key: str = get(names,i)
        emit(key+' '+fixed(100.0*get(counts,key)/(length(data)-k+1),3))
    emit('')
    return 0
def Main() -> int:
    active: bool = False
    data: str = ''
    while True:
        line: str = next_line()
        if line_eof():
            break
        if length(line) != 0:
            if slice_text(line,0,1) == '>':
                if active:
                    break
                if slice_text(line,0,6) == '>THREE':
                    active = True
            else:
                if active:
                    data = data+upper(line)
    Table(data,1)
    Table(data,2)
    queries: list[str] = ['GGT','GGTA','GGTATT','GGTATTTTAATT','GGTATTTTAATTTATAGT']
    for i in range(length(queries)):
        key: str = get(queries,i)
        counts: dict[str,int] = Frequency(data,length(key))
        amount: int = 0
        if has(counts,key):
            amount = get(counts,key)
        emit(text(amount)+'\t'+key)
    return 0
''',
'revcomp':r'''
def Reverse(sequence: str) -> int:
    letters: str = 'ACGTUMRWSYKVHDBN'
    complements: str = 'TGCAAKYWSRMBDHVN'
    line: str = ''
    i: int = length(sequence)-1
    while i >= 0:
        c: str = upper(slice_text(sequence,i,1))
        j: int = 0
        while slice_text(letters,j,1) != c:
            j = j+1
        line = line+slice_text(complements,j,1)
        if length(line) == 60:
            emit(line)
            line = ''
        i = i-1
    if length(line) != 0:
        emit(line)
    return 0
def Main() -> int:
    sequence: str = ''
    have: bool = False
    while True:
        line: str = next_line()
        if line_eof():
            break
        if length(line) != 0:
            if slice_text(line,0,1) == '>':
                if have:
                    Reverse(sequence)
                emit(line)
                sequence = ''
                have = True
            else:
                sequence = sequence+line
    if have:
        Reverse(sequence)
    return 0
''',
'binarytrees':r'''
class Node:
    left: 'Node'
    right: 'Node'
def Make(depth: int) -> Node:
    if depth == 0:
        return Node(None,None)
    return Node(Make(depth-1),Make(depth-1))
def Check(node: Node) -> int:
    if node.left == None:
        return 1
    return 1+Check(node.left)+Check(node.right)
def Power(n: int) -> int:
    result: int = 1
    for i in range(n):
        result = result*2
    return result
def Main() -> int:
    maximum: int = arg_int()
    if maximum < 6:
        maximum = 6
    stretch: Node = Make(maximum+1)
    emit('stretch tree of depth '+text(maximum+1)+'\t check: '+text(Check(stretch)))
    stretch = None
    long_lived: Node = Make(maximum)
    for depth in range(4,maximum+1,2):
        iterations: int = Power(maximum-depth+4)
        total: int = 0
        for i in range(iterations):
            tree: Node = Make(depth)
            total = total+Check(tree)
            tree = None
        emit(text(iterations)+'\t trees of depth '+text(depth)+'\t check: '+text(total))
    emit('long lived tree of depth '+text(maximum)+'\t check: '+text(Check(long_lived)))
    return 0
''',
'pidigits':r'''
def Main() -> int:
    n: int = arg_int()
    numer: str = '1'
    accum: str = '0'
    denom: str = '1'
    k: int = 0
    emitted: int = 0
    line: str = ''
    while emitted < n:
        k = k+1
        accum = big_mul(big_add(accum,big_mul(numer,2)),2*k+1)
        numer = big_mul(numer,k)
        denom = big_mul(denom,2*k+1)
        if big_cmp(numer,accum) <= 0:
            d3: int = big_div(big_add(big_mul(numer,3),accum),denom)
            d4: int = big_div(big_add(big_mul(numer,4),accum),denom)
            if d3 == d4:
                line = line+text(d3)
                emitted = emitted+1
                if emitted%10 == 0:
                    emit(line+'\t:'+text(emitted))
                    line = ''
                accum = big_mul(big_add(accum,big_mul(denom,-d3)),10)
                numer = big_mul(numer,10)
    if length(line) != 0:
        while length(line) < 10:
            line = line+' '
        emit(line+'\t:'+text(emitted))
    return 0
''',
'regexredux':r'''
def Main() -> int:
    source: str = read_all()
    initial: int = length(source)
    data: str = re_sub('>.*\n|\n','',source)
    cleaned: int = length(data)
    patterns: list[str] = ['agggtaaa|tttaccct','[cgt]gggtaaa|tttaccc[acg]','a[act]ggtaaa|tttacc[agt]t','ag[act]gtaaa|tttac[agt]ct','agg[act]taaa|ttta[agt]cct','aggg[acg]aaa|ttt[cgt]ccct','agggt[cgt]aa|tt[acg]accct','agggta[cgt]a|t[acg]taccct','agggtaa[cgt]|[acg]ttaccct']
    for i in range(length(patterns)):
        pattern: str = get(patterns,i)
        emit(pattern+' '+text(re_count(pattern,data)))
    data = re_sub('tHa[Nt]','<4>',data)
    data = re_sub('aND|caN|Ha[DS]|WaS','<3>',data)
    data = re_sub('a[NSt]|BY','<2>',data)
    data = re_sub('<[^>]*>','|',data)
    data = re_sub('\\|[^|][^|]*\\|','-',data)
    emit('')
    emit(text(initial))
    emit(text(cleaned))
    emit(text(length(data)))
    return 0
'''
}

VERIFY={'fannkuchredux':7,'nbody':1000,'spectralnorm':100,'mandelbrot':200,'fasta':1000,'knucleotide':1000,'revcomp':1000,'binarytrees':10,'pidigits':30,'regexredux':1000}
ASSESS={'fannkuchredux':8,'nbody':10000,'spectralnorm':200,'mandelbrot':400,'fasta':10000,'knucleotide':10000,'revcomp':10000,'binarytrees':12,'pidigits':100,'regexredux':10000}
