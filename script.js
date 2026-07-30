const glyph = { w:{k:'♔',q:'♕',r:'♖',b:'♗',n:'♘',p:'♙'}, b:{k:'♚',q:'♛',r:'♜',b:'♝',n:'♞',p:'♟'} };
const files = 'abcdefgh';
let board, turn, selected, legal, history, captured, flipped, clocks, enPassant, gameOver;
let gameVersion = 0;
const DEFAULT_WHITE_NAME = 'Midday';
const DEFAULT_BLACK_NAME = 'Midnight';
let whiteName = localStorage.getItem('velvet-chess-white-name') || DEFAULT_WHITE_NAME;
let blackName = localStorage.getItem('velvet-chess-black-name') || DEFAULT_BLACK_NAME;

const PIECE_VALUE = { p:1, n:3, b:3, r:5, q:9, k:0 };

function evaluatePosition(position, color) {
  let score = 0;
  for (let r = 0; r < 8; r++) {
    for (let c = 0; c < 8; c++) {
      const piece = position[r][c];
      if (!piece) continue;
      const type = piece.toLowerCase();
      const pColor = side(piece);
      const sign = pColor === color ? 1 : -1;
      
      let val = 0;
      if (type === 'p') val = 100;
      else if (type === 'n') val = 300;
      else if (type === 'b') val = 300;
      else if (type === 'r') val = 500;
      else if (type === 'q') val = 900;
      else if (type === 'k') val = 20000;
      
      let posBonus = 0;
      if (type === 'p') {
        const rankBonus = pColor === 'w' ? (7 - r) : r;
        posBonus += rankBonus * 12;
        if (c >= 2 && c <= 5) posBonus += 10;
      } else if (type === 'n') {
        const distFromCenter = Math.abs(3.5 - r) + Math.abs(3.5 - c);
        posBonus += Math.max(0, 6 - distFromCenter) * 10;
      } else if (type === 'b') {
        const distFromCenter = Math.abs(3.5 - r) + Math.abs(3.5 - c);
        posBonus += Math.max(0, 6 - distFromCenter) * 8;
      } else if (type === 'r') {
        if (c === 3 || c === 4) posBonus += 15;
        if ((pColor === 'w' && r === 1) || (pColor === 'b' && r === 6)) {
          posBonus += 25;
        }
      } else if (type === 'q') {
        const distFromCenter = Math.abs(3.5 - r) + Math.abs(3.5 - c);
        posBonus += Math.max(0, 6 - distFromCenter) * 5;
      } else if (type === 'k') {
        const inCorner = (c <= 2 || c >= 5);
        if (inCorner) posBonus += 15;
      }
      
      score += sign * (val + posBonus);
    }
  }
  if (inCheck(other(color), position)) {
    score += 45;
  }
  return score;
}

function getLegalMoves(r, c, position, color, ep) {
  const piece = position[r][c];
  if (!piece || side(piece) !== color) return [];
  return pseudoMoves(r, c, position, ep).filter(move => !inCheck(color, applyMove(position, r, c, move)));
}

function getAllLegalMoves(position, color, ep) {
  const moves = [];
  for (let r = 0; r < 8; r++) {
    for (let c = 0; c < 8; c++) {
      if (position[r][c] && side(position[r][c]) === color) {
        const pieceMoves = getLegalMoves(r, c, position, color, ep);
        for (const m of pieceMoves) {
          moves.push({ fromR: r, fromC: c, move: m });
        }
      }
    }
  }
  return moves;
}

function analyzeMoveLocal(entry) {
  const beforeBoard = entry.board;
  const beforeColor = side(entry.piece);
  const beforeEp = entry.enPassant;
  const allMoves = getAllLegalMoves(beforeBoard, beforeColor, beforeEp);
  
  const fromR = 8 - parseInt(entry.from[1]);
  const fromC = files.indexOf(entry.from[0]);
  const toR = 8 - parseInt(entry.to[1]);
  const toC = files.indexOf(entry.to[0]);
  
  const matchedMove = allMoves.find(m => m.fromR === fromR && m.fromC === fromC && m.move.r === toR && m.move.c === toC);
  const playedMove = matchedMove ? matchedMove.move : { r: toR, c: toC };
  const playedBoard = applyMove(beforeBoard, fromR, fromC, playedMove);
  const playedEp = beforeBoard[fromR][fromC].toLowerCase() === 'p' && Math.abs(playedMove.r - fromR) === 2 ? { r:(fromR+playedMove.r)/2, c:fromC } : null;
  const playedScore = -searchPosition(playedBoard, other(beforeColor), playedEp, 3);
  
  const bestScore = searchPosition(beforeBoard, beforeColor, beforeEp, 3);
  return Math.max(0, bestScore - playedScore);
}

const STOCKFISH_WORKER_URL = 'https://cdn.jsdelivr.net/npm/stockfish@18.0.8/bin/stockfish-18-lite-single.js';

function parseFen(fen) {
  const [placement, active, , ep] = fen.split(' ');
  const board = Array.from({ length: 8 }, () => Array(8).fill(null));
  const ranks = placement.split('/');
  for (let r = 0; r < 8; r++) {
    let c = 0;
    for (const ch of ranks[r]) {
      if (/\\d/.test(ch)) {
        c += Number(ch);
      } else {
        board[r][c++] = ch;
      }
    }
  }
  return { board, active, ep: ep === '-' ? null : { r: 8 - Number(ep[1]), c: files.indexOf(ep[0]) } };
}

function computeEp(fromR, fromC, move, piece) {
  if (piece.toLowerCase() !== 'p' || Math.abs(move.r - fromR) !== 2) return null;
  return { r: (fromR + move.r) / 2, c: fromC };
}

function searchPosition(position, color, ep, depth, alpha = -Infinity, beta = Infinity) {
  if (depth === 0) return evaluatePosition(position, color);
  const legal = getAllLegalMoves(position, color, ep);
  if (legal.length === 0) return inCheck(color, position) ? -100000 : 0;
  let best = -Infinity;
  for (const { fromR, fromC, move } of legal) {
    const nextBoard = applyMove(position, fromR, fromC, move);
    const nextEp = computeEp(fromR, fromC, move, position[fromR][fromC]);
    const score = -searchPosition(nextBoard, other(color), nextEp, depth - 1, -beta, -alpha);
    if (score > best) best = score;
    if (score > alpha) alpha = score;
    if (alpha >= beta) break;
  }
  return best;
}

class StockfishAnalyzer {
  constructor() {
    this.worker = null;
    this.queue = [];
    this.current = null;
    this.ready = null;
    this.failed = false;
    this.useLocal = false;
  }

  start() {
    if (this.ready) return this.ready;
    this.ready = fetch(STOCKFISH_WORKER_URL)
      .then(response => {
        if (!response.ok) throw new Error('The Stockfish worker could not be downloaded.');
        return response.text();
      })
      .then(source => new Promise((resolve, reject) => {
        try {
          const wasmUrl = STOCKFISH_WORKER_URL.replace(/\.js$/, '.wasm');
          const workerSource = source.replaceAll('stockfish-18-lite-single.wasm', wasmUrl);
          const loader = URL.createObjectURL(new Blob([workerSource], { type: 'application/javascript' }));
          this.worker = new Worker(loader);
          URL.revokeObjectURL(loader);
          this.worker.onmessage = event => this.receive(String(event.data));
          this.worker.onerror = () => this.fail(new Error('The Stockfish worker could not be loaded.'));
          this.readyResolve = resolve;
          this.readyReject = reject;
          this.worker.postMessage('uci');
          this.worker.postMessage('isready');
        } catch (err) {
          reject(err);
        }
      }))
      .catch(error => {
        this.useLocal = true;
        console.warn('Stockfish load failed. Using local engine instead:', error);
      });
    return this.ready;
  }

  receive(line) {
    if (line === 'readyok') { this.readyResolve?.(); return; }
    if (!this.current) return;
    const score = line.match(/\bscore\s+(cp|mate)\s+(-?\d+)/);
    if (score) this.current.score = { type: score[1], value: Number(score[2]) };
    if (line.startsWith('bestmove ')) {
      const job = this.current;
      this.current = null;
      job.resolve(job.score || { type: 'cp', value: 0 });
      this.drain();
    }
  }

  analyze(fen) {
    return this.start().then(() => {
      if (this.useLocal || !this.worker) {
        return { type: 'cp', value: this.localAnalyze(fen) };
      }
      return new Promise((resolve, reject) => {
        this.queue.push({ fen, resolve, reject, score: null });
        this.drain();
      });
    }).catch(() => ({ type: 'cp', value: this.localAnalyze(fen) }));
  }

  drain() {
    if (this.current || !this.queue.length || this.failed || this.useLocal || !this.worker) return;
    this.current = this.queue.shift();
    this.worker.postMessage(`position fen ${this.current.fen}`);
    this.worker.postMessage('go depth 10');
  }

  localAnalyze(fen) {
    const { board, active, ep } = parseFen(fen);
    return searchPosition(board, active, ep, 3);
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

function evaluationFromScore(score, active) {
  const raw = scoreToCentipawns(score);
  return active === 'w' ? raw : -raw;
}

function formatEvaluation(cp) {
  if (Math.abs(cp) >= 100000) return cp > 0 ? 'White mates' : 'Black mates';
  const sign = cp > 0 ? '+' : cp < 0 ? '-' : '';
  return `${sign}${Math.abs(cp / 100).toFixed(2)}`;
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
  
  analyzer.analyze(beforeFen)
    .then(before => analyzer.analyze(afterFen).then(after => ({before, after})))
    .then(({before, after}) => {
      if (version !== gameVersion || !history.includes(entry)) return;
      const best = scoreToCentipawns(before);
      const played = -scoreToCentipawns(after);
      const loss = Math.max(0, best - played);
      const value = evaluationFromScore(after, turn);
      const label = classifyMove(loss, sacrifice && loss <= 10);
      entry.analysis = { state: 'done', label, loss, detail: `${loss} cp loss (Stockfish)`, value };
      if (['Brilliant','Very Bad','Blunder'].includes(label)) toast(`${label}: ${entry.from}–${entry.to}`);
      render();
    })
    .catch(() => {
      if (version !== gameVersion || !history.includes(entry)) return;
      try {
        const loss = analyzeMoveLocal(entry);
        const { board: afterBoard, active, ep } = parseFen(afterFen);
        const evalScore = searchPosition(afterBoard, active, ep, 3);
        const value = evaluationFromScore({ type:'cp', value: evalScore }, active);
        const label = classifyMove(loss, sacrifice && loss <= 10);
        entry.analysis = { state: 'done', label, loss, detail: `${loss} cp loss (Local)`, value };
        if (['Brilliant','Very Bad','Blunder'].includes(label)) toast(`${label}: ${entry.from}–${entry.to}`);
        render();
      } catch (e) {
        if (version !== gameVersion || !history.includes(entry)) return;
        entry.analysis = { state: 'error', label: 'Unavailable', detail: 'Analysis failed' };
        render();
      }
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
  document.getElementById('white-name').textContent = whiteName;
  document.getElementById('black-name').textContent = blackName;
  const status = gameOver || (checked ? `${turn==='w'?whiteName:blackName} is in check` : `${turn==='w'?whiteName:blackName} to move`);
  document.getElementById('turn-pill').textContent = gameOver ? 'GAME OVER' : checked ? 'CHECK' : `${(turn==='w'?whiteName:blackName).toUpperCase()}’S TURN`;
  document.getElementById('status').textContent=status;
  const feedback=history.at(-1)?.analysis, card=document.getElementById('analysis-card');
  document.getElementById('analysis-label').textContent=feedback?.state==='pending' ? 'Analyzing move…' : feedback?.label || 'Ready to analyze';
  document.getElementById('analysis-detail').textContent=feedback?.detail || 'Feedback appears after each move.';
  card.dataset.state=feedback?.state === 'error' ? 'error' : feedback?.state || 'idle';

  const evalTextEl = document.getElementById('eval-text');
  const evalBar = document.getElementById('eval-bar');
  if (feedback?.value !== undefined) {
    const value = feedback.value;
    const magnitude = Math.min(1000, Math.abs(value));
    const percent = Math.min(50, (magnitude / 1000) * 50);
    if (value > 0) {
      evalTextEl.textContent = `White +${(value / 100).toFixed(2)}`;
      evalBar.style.top = `${50 - percent}%`;
      evalBar.style.bottom = '50%';
      evalBar.classList.add('adv-white');
      evalBar.classList.remove('adv-black');
    } else if (value < 0) {
      evalTextEl.textContent = `Black +${(Math.abs(value) / 100).toFixed(2)}`;
      evalBar.style.top = '50%';
      evalBar.style.bottom = `${50 - percent}%`;
      evalBar.classList.add('adv-black');
      evalBar.classList.remove('adv-white');
    } else {
      evalTextEl.textContent = 'Equal position';
      evalBar.style.top = '50%';
      evalBar.style.bottom = '50%';
      evalBar.classList.remove('adv-white', 'adv-black');
    }
  } else {
    evalTextEl.textContent = 'Equal position';
    evalBar.style.top = '50%';
    evalBar.style.bottom = '50%';
    evalBar.classList.remove('adv-white', 'adv-black');
  }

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
  if(!hasLegalMove(turn)) { gameOver=inCheck(turn) ? `${turn==='w'?whiteName:blackName} is checkmated` : 'Draw by stalemate'; toast(gameOver); }
  else if(inCheck(turn)) toast(`${turn==='w'?whiteName:blackName} is in check`);
  render();
  queueMoveAnalysis(entry,beforeFen,afterFen,sacrifice,version);
}

function moveMarkup(move) {
  if (!move) return '';
  return `<span class="move-entry">${move.from}${move.taken?'×':''}${move.to}</span>`;
}
function renderMoves() { const el=document.getElementById('moves'); if(!history.length) { el.innerHTML='<p class="empty-state">The board is ready.<br>White moves first.</p>'; return; } let html=''; for(let i=0;i<history.length;i+=2) { const a=history[i], b=history[i+1]; html+=`<div class="move-row"><span>${i/2+1}.</span>${moveMarkup(a)}${moveMarkup(b)}</div>`; } el.innerHTML=html; el.scrollTop=el.scrollHeight; }
function format(time) { return `${String(Math.floor(time/60)).padStart(2,'0')}:${String(time%60).padStart(2,'0')}`; }
function tick() { if(gameOver) return; clocks[turn]=Math.max(0,clocks[turn]-1); document.getElementById(turn==='w'?'white-clock':'black-clock').textContent=format(clocks[turn]); }
function reset() { gameVersion++; board=freshBoard(); turn='w'; selected=null; legal=[]; history=[]; captured={w:[],b:[]}; enPassant=null; gameOver=''; clocks={w:600,b:600}; document.getElementById('white-clock').textContent='10:00'; document.getElementById('black-clock').textContent='10:00'; render(); toast('New game started'); }
function toast(message) { const el=document.getElementById('toast'); el.textContent=message; el.classList.add('show'); setTimeout(()=>el.classList.remove('show'),1800); }

document.getElementById('new-game').onclick=reset;
document.getElementById('undo').onclick=()=>{ const last=history.pop(); if(!last) return; gameVersion++; board=cloneBoard(last.board); enPassant=last.enPassant; captured={w:[...last.captured.w],b:[...last.captured.b]}; turn=side(last.piece); selected=null; legal=[]; gameOver=''; render(); };
document.getElementById('flip-board').onclick=()=>{flipped=!flipped;render();};
document.getElementById('resign').onclick=()=>{if(!gameOver){gameOver=`${turn==='w'?whiteName:blackName} resigned`;render();toast(gameOver);}};
document.getElementById('white-name').onclick = () => {
  const name = prompt("Enter White player name:", whiteName);
  if (name !== null) {
    whiteName = name.trim() || DEFAULT_WHITE_NAME;
    localStorage.setItem('velvet-chess-white-name', whiteName);
    render();
  }
};
document.getElementById('black-name').onclick = () => {
  const name = prompt("Enter Black player name:", blackName);
  if (name !== null) {
    blackName = name.trim() || DEFAULT_BLACK_NAME;
    localStorage.setItem('velvet-chess-black-name', blackName);
    render();
  }
};
document.addEventListener('keydown',event=>{if(event.key==='Escape'){selected=null;legal=[];render();}});
reset(); setInterval(tick,1000);
