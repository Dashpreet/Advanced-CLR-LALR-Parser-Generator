const express = require('express');
const { spawn } = require('child_process'); // Changed from exec to spawn
const path = require('path');

const app = express();
const PORT = 3000;

app.use(express.json());
app.use(express.static(path.join(__dirname, 'public')));

app.post('/api/compile', (req, res) => {
    const grammar = req.body.grammar;
    const expression = req.body.expression;
    
    const exeName = process.platform === 'win32' ? 'parser.exe' : 'parser';
    const executable = path.join(__dirname, exeName);
    
    const child = spawn(executable);
    let output = '';

    // TIMEOUT FAILSAFE: Kill process if it hangs for 3 seconds
    const timeout = setTimeout(() => {
        child.kill();
        if (!res.headersSent) {
            res.status(500).json({ error: 'C Engine crashed or entered an infinite loop.' });
        }
    }, 3000);

    child.stdout.on('data', (data) => output += data.toString());

    child.on('close', (code) => {
        clearTimeout(timeout); 
        
        // ADD THESE TWO LOGS SO WE CAN SEE WHAT HAPPENED:
        console.log(`[SERVER LOG] C Engine closed with exit code: ${code}`);
        console.log(`[SERVER LOG] Output captured: ${output ? 'Yes' : 'No (String is empty)'}`);

        if (!res.headersSent) {
            // If output is completely empty, send a specific warning to the UI
            if (output.trim() === '') {
                res.status(500).json({ error: 'C Engine ran, but returned completely empty text. (Check your EOF / formatting)' });
            } else {
                res.json({ result: output });
            }
        }
    });

    child.stdin.write(grammar + "\n---\n" + expression + "\n");
    child.stdin.end(); 
});
app.listen(PORT, () => {
    console.log(`Server locked in and running at http://localhost:${PORT}`);
});