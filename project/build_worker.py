"""Build the native storage worker with the same CE toolchain as sensus-dump."""
import importlib.util
import os
from pathlib import Path

project = Path(__file__).resolve().parents[1]
dump = Path(os.environ.get("SENSUS_DUMP", project.parent / "sensus-dump")).resolve()
if not (dump / "build.py").is_file():
    raise SystemExit("Set SENSUS_DUMP to the sensus-dump checkout containing build.py")
spec = importlib.util.spec_from_file_location("dump_build", dump / "build.py")
ce = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ce)
ce.INCLUDES.append(ce.ROOT)
ce.compile_ce(project / "src/worker/Worker.cpp", project / "app/CaptureWorker.exe")
for name, prefix in (("nor", "NRP"), ("emmc", "GAP")):
    source = ce.ROOT / (name + "-dump") / "src/driver.cpp"
    ce.compile_ce(source, project / "app" / (name + "-reader.dll"), prefix)
