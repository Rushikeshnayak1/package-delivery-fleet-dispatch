"""Integration tests using real application processes, isolated temporary data."""
import pathlib
import subprocess
import tempfile
import sys

root = pathlib.Path(__file__).resolve().parents[1]
exe = root / ('dispatch.exe' if sys.platform == 'win32' else 'dispatch')
evidence = root / 'evidence'

def run(folder, commands):
    process = subprocess.run([str(exe), str(folder)], input='\n'.join(commands) + '\n',
                             text=True, capture_output=True, cwd=root, timeout=30)
    if process.returncode:
        raise AssertionError(process.stdout + process.stderr)
    return process.stdout

with tempfile.TemporaryDirectory(prefix='dispatch_cli_') as temp:
    folder = pathlib.Path(temp) / 'data'
    commands = ['7', '6',                     # seed six records
                '3', '1',                    # PKG2 dispatched
                '3', 'PKG2', 'Recipient unavailable',
                '4', 'PKG2', '1',             # retry and dispatch again
                '2', 'PKG2', 'Delivered safely', '0',
                '1', '5', 'PKG1', 'Updated Demo', 'New Synthetic Address',
                '6', 'PKG3', '7', 'PKG3', '0',
                '4', '1', '2', '3', '4', 'PKG2', '0', '0']
    transcript = run(folder, commands)
    assert transcript.count('PKG2 -> driver') == 2
    assert 'Delivered: 1' in transcript
    assert 'Cancelled: 0' in transcript
    assert 'Pending: 4' in transcript
    assert 'Save successful.' in transcript
    (evidence / 'demo_session.txt').write_text(transcript)
    second = run(folder, ['1', '2', 'PKG2', '0', 'bad', '99', '0'])
    assert 'Startup load successful.' in second
    assert 'Delivered | attempts 2' in second
    assert 'Enter a whole number from 0 to 7.' in second
    (evidence / 'restart_session.txt').write_text(second)
    failed = run(folder, ['1', '2', 'NOT_FOUND', '0'])
    assert 'Tracking number not found' in failed
    # A failed startup must preserve the exact corrupt source, without auto-saving over it.
    (folder / 'dispatch.txt').write_text('CORRUPT')
    bad = subprocess.run([str(exe), str(folder)], input='0\n', text=True, capture_output=True, timeout=10)
    assert bad.returncode == 1 and (folder / 'dispatch.txt').read_text() == 'CORRUPT'
    # EOF follows the same safe save path as exit.
    fresh = pathlib.Path(temp) / 'eof'
    eof = subprocess.run([str(exe), str(fresh)], input='', text=True, capture_output=True, timeout=10)
    assert eof.returncode == 0 and (fresh / 'dispatch.txt').exists()

print('PASS: complete menu workflow and retry')
print('PASS: a second process restores delivered state and attempt count')
print('PASS: invalid numeric menu input recovers')
print('PASS: unknown tracking number returns safely to main menu')
print('PASS: corrupt startup preserves original file and returns failure')
print('PASS: EOF saves an empty snapshot and exits cleanly')
print('TOTAL 6 CLI integration scenarios passed.')
