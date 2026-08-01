const path = require('path');
const { spawn } = require('child_process');
const express = require('express');
const bodyParser = require('body-parser');

const app = express();
const enginePath = path.resolve(__dirname, '..', 'build', 'engine.exe');

app.use(bodyParser.json());
app.use(express.static(path.resolve(__dirname, '..')));
app.use((req, res, next) => {
  res.header('Access-Control-Allow-Origin', '*');
  res.header('Access-Control-Allow-Headers', 'Origin, X-Requested-With, Content-Type, Accept');
  res.header('Access-Control-Allow-Methods', 'GET, POST, OPTIONS');
  if (req.method === 'OPTIONS') return res.sendStatus(200);
  next();
});

function runEngine(commands) {
  return new Promise((resolve, reject) => {
    const child = spawn(enginePath, [], { stdio: ['pipe', 'pipe', 'pipe'] });
    let stdout = '';
    let stderr = '';

    child.stdout.on('data', chunk => {
      stdout += chunk.toString();
    });

    child.stderr.on('data', chunk => {
      stderr += chunk.toString();
    });

    child.on('error', reject);
    child.on('exit', code => {
      if (code !== 0) {
        return reject(new Error(stderr.trim() || `engine exited with code ${code}`));
      }
      resolve(stdout.trim());
    });

    child.stdin.end(`${commands.join('\n')}\nquit\n`);
  });
}

app.post('/position', async (req, res) => {
  try {
    const fen = req.body.fen || 'startpos';
    const result = await runEngine([`position ${fen}`]);
    res.json({ result });
  } catch (error) {
    res.status(500).json({ error: error.message });
  }
});

app.get('/moves', async (req, res) => {
  try {
    const fen = req.query.fen || 'startpos';
    const result = await runEngine([`position ${fen}`, 'moves']);
    res.json({ moves: result.trim().split(/\s+/).filter(Boolean) });
  } catch (error) {
    res.status(500).json({ error: error.message });
  }
});

app.post('/make', async (req, res) => {
  try {
    const move = req.body.move;
    if (!move) return res.status(400).json({ error: 'missing move' });
    const result = await runEngine([`make ${move}`]);
    res.json({ result });
  } catch (error) {
    res.status(500).json({ error: error.message });
  }
});

app.get('/fen', async (req, res) => {
  try {
    const fen = await runEngine(['fen']);
    res.json({ fen });
  } catch (error) {
    res.status(500).json({ error: error.message });
  }
});

app.get('/eval', async (req, res) => {
  try {
    const evalValue = await runEngine(['eval']);
    res.json({ eval: parseInt(evalValue, 10) });
  } catch (error) {
    res.status(500).json({ error: error.message });
  }
});

app.get('/status', async (req, res) => {
  try {
    const status = await runEngine(['status']);
    res.json({ status });
  } catch (error) {
    res.status(500).json({ error: error.message });
  }
});

app.get('/health', (req, res) => {
  res.json({ status: 'ok' });
});

const server = app.listen(3000, () => {
  console.log('Chess engine proxy running on http://localhost:3000');
});

server.on('error', error => {
  if (error.code === 'EADDRINUSE') {
    console.warn('Port 3000 is already in use. The proxy is already running or another process is using it.');
    process.exit(0);
  } else {
    throw error;
  }
});
