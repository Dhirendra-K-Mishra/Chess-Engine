const glyph = { w:{k:'♔',q:'♕',r:'♖',b:'♗',n:'♘',p:'♙'}, b:{k:'♚',q:'♛',r:'♜',b:'♝',n:'♞',p:'♟'} };
const files = 'abcdefgh';
let board, turn, selected, legal, history, captured, flipped, clocks, enPassant, gameOver;
let gameVersion = 0;

const STOCKFISH_WORKER_URL = 'https://cdn.jsdelivr.net/npm/stockfish@18.0.8/bin/stockfish-18-lite-single.js';
const PIECE_VALUE = { p:1, n:3, b:3, r:5, q:9, k:0 };

class StockfishAnalyzer {
  constructor() { this.worker=null; this.queue=[]; this.current=null; this.ready=null; this.failed=false; }

  start() {
    if (this.ready) return this.ready;
    this.ready = fetch(STOCKFISH_WORKER_URL).then(response => {
      if (!response.ok) throw new Error('The Stockfish worker could not be downloaded.');
      return response.text();
    }).then(source => new Promise((resolve, reject) => {
      const wasmUrl=STOCKFISH_WORKER_URL.replace(/\.js$/, '.wasm');
      const workerSource=source.replaceAll('stockfish-18-lite-single.wasm', wasmUrl);
      const loader=URL.createObjectURL(new Blob([workerSource], {type:'application/javascript'}));
      this.worker=new Worker(loader); URL.revokeObjectURL(loader);
      this.worker.onmessage=event => this.receive(String(event.data));
      this.worker.onerror=() => this.fail(new Error('The Stockfish worker could not be loaded.'));
      this.worker.postMessage('uci'); this.worker.postMessage('isready');
      this.readyResolve=resolve; this.readyReject=reject;
    }));
    this.ready.catch(error => this.fail(error));
    return this.ready;
  }

  receive(line) {
    if (line === 'readyok') { this.readyResolve?.(); return; }
    if (!this.current) return;
    const score = line.match(/\bscore\s+(cp|mate)\s+(-?\d+)/);
    if (score) this.current.score={type:score[1], value:Number(score[2])};
    if (line.startsWith('bestmove ')) {
      const job=this.current; this.current=null;
      job.resolve(job.score || {type:'cp',value:0}); this.drain();
    }
  }

  fail(error) {
    this.failed=true; this.readyReject?.(error);
    if (this.current) { this.current.reject(error); this.current=null; }
    while(this.queue.length) this.queue.shift().reject(error);
  }

  analyze(fen) {
    return this.start().then(() => new Promise((resolve,reject) => { this.queue.push({fen,resolve,reject,score:null}); this.drain(); }));
  }

  drain() {
    if (this.current || !this.queue.length || this.failed) return;
    this.current=this.queue.shift();
    this.worker.postMessage(`position fen ${this.current.fen}`);
    this.worker.postMessage('go depth 10');
  }
}

const analyzer = new StockfishAnalyzer();

const freshBoard = () => [
  ['r','n','b','q','k','b','n','r'], Array(8).fill('p'), ...Array.from({length:4}, () => Array(8).fill(null)),
  Array(8).fill('P'), ['R','N','B','Q','K','B','N','R']
];
const cloneBoard = position => position.map(row => [...row]);
const side = piece => piece === piece?.toUpperCase() ? 'w' : 'b';
const nameAt = (r,c) => files[c] + (8-r);
const inside = (r,c) => r >= 0 && r < 8 && c >= 0 && c < 8;
const other = color => color === 'w' ? 'b' : 'w';

function positionToFen(position, sideToMove, epSquare) {
  const placement=position.map(row => {
    let empty=0, rank='';
    for (const piece of row) { if (piece) { if(empty) rank+=empty; empty=0; rank+=piece; } else empty++; }
    return rank+(empty || '');
  }).join('/');
  const ep=epSquare ? nameAt(epSquare.r,epSquare.c) : '-';
  return `${placement} ${sideToMove} - ${ep} 0 ${Math.floor(history.length/2)+1}`;
}

function scoreToCentipawns(score) {
  if (score.type === 'cp') return score.value;
  return score.value > 0 ? 100000-score.value : -100000-score.value;
}

function classifyMove(loss, isSacrifice) {
  if (loss <= 10 && isSacrifice) return 'Brilliant';
  if (loss <= 15) return 'Great';
  if (loss <= 35) return 'Excellent';
  if (loss <= 70) return 'Good';
  if (loss <= 120) return 'Normal';
  if (loss <= 220) return 'Bad';
  if (loss <= 450) return 'Very Bad';
  return 'Blunder';
}

function isSacrificialMove(fromR, fromC, move, piece) {
  const value=PIECE_VALUE[piece.toLowerCase()] || 0;
  const after=applyMove(board,fromR,fromC,move);
  return value >= 3 && !move.enPassant && !board[move.r][move.c] && squareAttacked(move.r,move.c,other(side(piece)),after);
}

function queueMoveAnalysis(entry, beforeFen, afterFen, sacrifice, version) {
  entry.analysis={state:'pending'};
  render();
  analyzer.analyze(beforeFen).then(before => analyzer.analyze(afterFen).then(after => ({before,after}))).then(({before,after}) => {
    if (version !== gameVersion || !history.includes(entry)) return;
    const best=scoreToCentipawns(before);
    const played=-scoreToCentipawns(after);
    const loss=Math.max(0, best-played);
    const label=classifyMove(loss, sacrifice && loss <= 10);
    entry.analysis={state:'done',label,loss,detail:`${loss} cp loss`};
    if (['Brilliant','Very Bad','Blunder'].includes(label)) toast(`${label}: ${entry.from}–${entry.to}`);
    render();
  }).catch(() => {
    if (version !== gameVersion || !history.includes(entry)) return;
    entry.analysis={state:'error',label:'Unavailable',detail:'Engine unavailable'}; render();
  });
}

function addSlide(moves, r, c, dr, dc, color, position) {
  for (let nr=r+dr, nc=c+dc; inside(nr,nc); nr+=dr, nc+=dc) {
    if (!position[nr][nc]) moves.push({r:nr,c:nc});
    else { if (side(position[nr][nc]) !== color) moves.push({r:nr,c:nc}); break; }
  }
}

function pseudoMoves(r, c, position=board, ep=enPassant) {
  const piece=position[r][c]; if (!piece) return [];
  const color=side(piece), type=piece.toLowerCase(), moves=[];
  const add=(nr,nc)=>{ if (inside(nr,nc) && (!position[nr][nc] || side(position[nr][nc]) !== color)) moves.push({r:nr,c:nc}); };
  if (type === 'p') {
    const direction=color === 'w' ? -1 : 1, start=color === 'w' ? 6 : 1;
    if (inside(r+direction,c) && !position[r+direction][c]) {
      moves.push({r:r+direction,c});
      if (r === start && !position[r+2*direction][c]) moves.push({r:r+2*direction,c});
    }
    for (const dc of [-1,1]) {
      if (inside(r+direction,c+dc) && position[r+direction][c+dc] && side(position[r+direction][c+dc]) !== color) moves.push({r:r+direction,c:c+dc});
      if (ep && ep.r === r+direction && ep.c === c+dc && position[r][c+dc]?.toLowerCase() === 'p' && side(position[r][c+dc]) !== color) moves.push({r:ep.r,c:ep.c,enPassant:true});
    }
  }
  if (type === 'n') [[-2,-1],[-2,1],[-1,-2],[-1,2],[1,-2],[1,2],[2,-1],[2,1]].forEach(([dr,dc])=>add(r+dr,c+dc));
  if (type === 'k') for(let dr=-1;dr<=1;dr++) for(let dc=-1;dc<=1;dc++) if(dr || dc) add(r+dr,c+dc);
  if (type === 'r' || type === 'q') [[1,0],[-1,0],[0,1],[0,-1]].forEach(([dr,dc])=>addSlide(moves,r,c,dr,dc,color,position));
  if (type === 'b' || type === 'q') [[1,1],[1,-1],[-1,1],[-1,-1]].forEach(([dr,dc])=>addSlide(moves,r,c,dr,dc,color,position));
  return moves;
}

function squareAttacked(r, c, attacker, position) {
  const pawnRow = r + (attacker === 'w' ? 1 : -1);
  for (const dc of [-1,1]) if (inside(pawnRow,c+dc) && position[pawnRow][c+dc] === (attacker === 'w' ? 'P' : 'p')) return true;
  for (const [dr,dc] of [[-2,-1],[-2,1],[-1,-2],[-1,2],[1,-2],[1,2],[2,-1],[2,1]]) if (inside(r+dr,c+dc) && position[r+dr][c+dc] === (attacker === 'w' ? 'N' : 'n')) return true;
  for (let dr=-1;dr<=1;dr++) for (let dc=-1;dc<=1;dc++) if ((dr || dc) && inside(r+dr,c+dc) && position[r+dr][c+dc] === (attacker === 'w' ? 'K' : 'k')) return true;
  const ray = (directions, pieces) => directions.some(([dr,dc]) => { for(let nr=r+dr,nc=c+dc;inside(nr,nc);nr+=dr,nc+=dc) { const p=position[nr][nc]; if(p) return side(p)===attacker && pieces.includes(p.toLowerCase()); } return false; });
  return ray([[1,0],[-1,0],[0,1],[0,-1]], ['r','q']) || ray([[1,1],[1,-1],[-1,1],[-1,-1]], ['b','q']);
}

function kingSquare(color, position) {
  const king=color === 'w' ? 'K' : 'k';
  for(let r=0;r<8;r++) for(let c=0;c<8;c++) if(position[r][c] === king) return {r,c};
  return null;
}
function inCheck(color, position=board) { const king=kingSquare(color,position); return king ? squareAttacked(king.r,king.c,other(color),position) : false; }

function applyMove(position, fromR, fromC, move) {
  const next=cloneBoard(position), piece=next[fromR][fromC];
  if (move.enPassant) next[fromR][move.c]=null;
  next[move.r][move.c]=piece.toLowerCase()==='p' && (move.r===0 || move.r===7) ? (side(piece)==='w'?'Q':'q') : piece;
  next[fromR][fromC]=null;
  return next;
}
function legalMoves(r,c) {
  const piece=board[r][c]; if (!piece || side(piece)!==turn) return [];
  return pseudoMoves(r,c).filter(move => !inCheck(turn,applyMove(board,r,c,move)));
}
function hasLegalMove(color) { for(let r=0;r<8;r++) for(let c=0;c<8;c++) if(board[r][c] && side(board[r][c])===color) { const previous=turn; turn=color; const options=legalMoves(r,c); turn=previous; if(options.length) return true; } return false; }

function render() {
  const el=document.getElementById('board'); el.innerHTML=''; const checked=inCheck(turn), checkedKing=checked ? kingSquare(turn,board) : null;
  for(let vr=0;vr<8;vr++) for(let vc=0;vc<8;vc++) {
    const r=flipped?7-vr:vr, c=flipped?7-vc:vc, piece=board[r][c], sq=document.createElement('button');
    sq.className=`square ${(r+c)%2?'dark':'light'}`; sq.dataset.r=r; sq.dataset.c=c;
    if(selected?.[0]===r && selected?.[1]===c) sq.classList.add('selected');
    const target=legal.find(move=>move.r===r && move.c===c); if(target) { sq.classList.add('legal'); if(piece || target.enPassant) sq.classList.add('capture'); }
    if(history.at(-1)?.from===nameAt(r,c) || history.at(-1)?.to===nameAt(r,c)) sq.classList.add('last-move');
    if(checkedKing?.r===r && checkedKing?.c===c) sq.classList.add('in-check');
    if(piece) { const span=document.createElement('span'); span.className=`piece ${side(piece)==='w'?'white':'black'}`; span.textContent=glyph[side(piece)][piece.toLowerCase()]; sq.append(span); }
    sq.addEventListener('click', clickSquare); el.append(sq);
  }
  document.getElementById('move-total').textContent=history.length;
  document.getElementById('capture-total').textContent=captured.w.length+captured.b.length;
  document.getElementById('white-captured').textContent=captured.b.map(p=>glyph.b[p.toLowerCase()]).join('');
  document.getElementById('black-captured').textContent=captured.w.map(p=>glyph.w[p.toLowerCase()]).join('');
  const status=gameOver || (checked ? `${turn==='w'?'White':'Black'} is in check` : `${turn==='w'?'White':'Black'} to move`);
  document.getElementById('turn-pill').textContent=gameOver ? 'GAME OVER' : checked ? 'CHECK' : turn==='w' ? 'YOUR TURN' : 'MIDNIGHT’S TURN';
  document.getElementById('status').textContent=status;
  const feedback=history.at(-1)?.analysis, card=document.getElementById('analysis-card');
  document.getElementById('analysis-label').textContent=feedback?.state==='pending' ? 'Analyzing move…' : feedback?.label || 'Ready to analyze';
  document.getElementById('analysis-detail').textContent=feedback?.detail || 'Feedback appears after each move.';
  card.dataset.state=feedback?.state === 'error' ? 'error' : feedback?.state || 'idle';
  renderMoves();
}

function clickSquare(event) {
  if(gameOver) return;
  const r=+event.currentTarget.dataset.r, c=+event.currentTarget.dataset.c, piece=board[r][c];
  const destination=legal.find(move=>move.r===r && move.c===c);
  if(selected && destination) { makeMove(selected[0],selected[1],destination); return; }
  if(piece && side(piece)===turn) { selected=[r,c]; legal=legalMoves(r,c); render(); }
  else { selected=null; legal=[]; render(); }
}

function makeMove(fromR, fromC, move) {
  const piece=board[fromR][fromC], taken=move.enPassant ? board[fromR][move.c] : board[move.r][move.c];
  const beforeFen=positionToFen(board,turn,enPassant), sacrifice=isSacrificialMove(fromR,fromC,move,piece);
  const entry={from:nameAt(fromR,fromC),to:nameAt(move.r,move.c),piece,taken,board:cloneBoard(board),enPassant:enPassant ? {...enPassant}:null,captured:{w:[...captured.w],b:[...captured.b]}};
  history.push(entry);
  board=applyMove(board,fromR,fromC,move); if(taken) captured[side(taken)].push(taken);
  enPassant=piece.toLowerCase()==='p' && Math.abs(move.r-fromR)===2 ? {r:(move.r+fromR)/2,c:fromC} : null;
  selected=null; legal=[]; turn=other(turn);
  const afterFen=positionToFen(board,turn,enPassant), version=gameVersion;
  if(!hasLegalMove(turn)) { gameOver=inCheck(turn) ? `${turn==='w'?'White':'Black'} is checkmated` : 'Draw by stalemate'; toast(gameOver); }
  else if(inCheck(turn)) toast(`${turn==='w'?'White':'Black'} is in check`);
  render();
  queueMoveAnalysis(entry,beforeFen,afterFen,sacrifice,version);
}

function moveMarkup(move) {
  if (!move) return '';
  const feedback=move.analysis;
  const badge=feedback?.state === 'pending' ? '<span class="move-feedback pending">…</span>' : feedback?.label ? `<span class="move-feedback ${feedback.label.toLowerCase().replace(' ','-')}">${feedback.label}</span>` : '';
  return `<span class="move-entry">${move.from}${move.taken?'×':''}${move.to}${badge}</span>`;
}
function renderMoves() { const el=document.getElementById('moves'); if(!history.length) { el.innerHTML='<p class="empty-state">The board is ready.<br>White moves first.</p>'; return; } let html=''; for(let i=0;i<history.length;i+=2) { const a=history[i], b=history[i+1]; html+=`<div class="move-row"><span>${i/2+1}.</span>${moveMarkup(a)}${moveMarkup(b)}</div>`; } el.innerHTML=html; el.scrollTop=el.scrollHeight; }
function format(time) { return `${String(Math.floor(time/60)).padStart(2,'0')}:${String(time%60).padStart(2,'0')}`; }
function tick() { if(gameOver) return; clocks[turn]=Math.max(0,clocks[turn]-1); document.getElementById(turn==='w'?'white-clock':'black-clock').textContent=format(clocks[turn]); }
function reset() { gameVersion++; board=freshBoard(); turn='w'; selected=null; legal=[]; history=[]; captured={w:[],b:[]}; enPassant=null; gameOver=''; clocks={w:600,b:600}; document.getElementById('white-clock').textContent='10:00'; document.getElementById('black-clock').textContent='10:00'; render(); toast('New game started'); }
function toast(message) { const el=document.getElementById('toast'); el.textContent=message; el.classList.add('show'); setTimeout(()=>el.classList.remove('show'),1800); }

document.getElementById('new-game').onclick=reset;
document.getElementById('undo').onclick=()=>{ const last=history.pop(); if(!last) return; gameVersion++; board=cloneBoard(last.board); enPassant=last.enPassant; captured={w:[...last.captured.w],b:[...last.captured.b]}; turn=side(last.piece); selected=null; legal=[]; gameOver=''; render(); };
document.getElementById('flip-board').onclick=()=>{flipped=!flipped;render();};
document.getElementById('resign').onclick=()=>{if(!gameOver){gameOver=`${turn==='w'?'White':'Black'} resigned`;render();toast(gameOver);}};
document.addEventListener('keydown',event=>{if(event.key==='Escape'){selected=null;legal=[];render();}});
reset(); setInterval(tick,1000);
