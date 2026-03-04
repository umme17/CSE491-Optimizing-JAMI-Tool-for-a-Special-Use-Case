import os
import subprocess
import csv
from pathlib import Path
from multiprocessing import Pool, Manager, cpu_count
import re
import time
import threading
from concurrent.futures import ThreadPoolExecutor, as_completed

# === INPUT: MANUAL PATHS ===
ALGO_SCRIPTS = [
    "/Users/tanvir/cse491-lin/algorithms/BKV_ID_algo_Array.cpp",
    "/Users/tanvir/cse491-lin/algorithms/BKV_ID_algo_LLD.cpp",
    "/Users/tanvir/cse491-lin/algorithms/BKV_SD_algo_2D.cpp",
    "/Users/tanvir/cse491-lin/algorithms/our_sd_algo.cpp",
    "/Users/tanvir/cse491-lin/algorithms/standard_sd_algo.cpp",
    "/Users/tanvir/cse491-lin/algorithms/greedy_gca.cpp",
    "/Users/tanvir/cse491-lin/algorithms/ID_coloring.cpp",
    # Newly added algorithms
    "/Users/tanvir/cse491-lin/algorithms/greedy_random.cpp",
    "/Users/tanvir/cse491-lin/algorithms/welsh-powell.cpp",
    "/Users/tanvir/cse491-lin/algorithms/Dsature(standard).cpp",
    "/Users/tanvir/cse491-lin/algorithms/greedyIS(independent).cpp",
    "/Users/tanvir/cse491-lin/algorithms/SL.cpp"
]

# Configuration - Optimized for 12-core CPU
DATASET_PATHS = [
    # Converted graph files from Dataset/graphs
    # "converted_graphs/bio/bio-celegans.edges",
    # "converted_graphs/bio/bio-diseasome.edges",
    # "converted_graphs/bio/bio-dmela.edges",
    # "converted_graphs/bio/bio-yeast.edges",
    # "converted_graphs/col/ca-AstroPh.edges",
    # "converted_graphs/col/ca-CSphd.edges",
    # "converted_graphs/col/ca-CondMat.edges",
    # "converted_graphs/col/ca-Erdos992.edges",
    # "converted_graphs/col/ca-GrQc.edges",
    # "converted_graphs/col/ca-HepPh.edges",
    # "converted_graphs/col/ca-MathSciNet.edges",
    # "converted_graphs/col/ca-citeseer.edges",
    # "converted_graphs/col/ca-coauthors-dblp.edges",
    # "converted_graphs/col/ca-dblp-2010.edges",
    # "converted_graphs/col/ca-dblp-2012.edges",
    # "converted_graphs/col/ca-hollywood-2009.edges",
    # "converted_graphs/col/ca-netscience.edges",
    # "converted_graphs/fb/socfb-A-anon.edges",
    # "converted_graphs/fb/socfb-B-anon.edges",
    # "converted_graphs/fb/socfb-Berkeley13.edges",
    # "converted_graphs/fb/socfb-CMU.edges",
    # "converted_graphs/fb/socfb-Duke14.edges",
    # "converted_graphs/fb/socfb-Indiana.edges",
    # "converted_graphs/fb/socfb-MIT.edges",
    # "converted_graphs/fb/socfb-OR.edges",
    # "converted_graphs/fb/socfb-Penn94.edges",
    # "converted_graphs/fb/socfb-Stanford3.edges",
    # "converted_graphs/fb/socfb-Texas84.edges",
    # "converted_graphs/fb/socfb-UCLA.edges",
    # "converted_graphs/fb/socfb-UCSB37.edges",
    # "converted_graphs/fb/socfb-UConn.edges",
    # "converted_graphs/fb/socfb-UF.edges",
    # "converted_graphs/fb/socfb-UIllinois.edges",
    # "converted_graphs/fb/socfb-Wisconsin87.edges",
    # "converted_graphs/fb/socfb-uci-uni.edges",
    # "converted_graphs/inf/inf-power.edges",
    # "converted_graphs/inf/inf-road-usa.edges",
    # "converted_graphs/inf/inf-roadNet-CA.edges",
    # "converted_graphs/inf/inf-roadNet-PA.edges",
    # "converted_graphs/int/ia-email-EU.edges",
    # "converted_graphs/int/ia-email-univ.edges",
    # "converted_graphs/int/ia-enron-large.edges",
    # "converted_graphs/int/ia-enron-only.edges",
    # "converted_graphs/int/ia-fb-messages.edges",
    # "converted_graphs/int/ia-infect-dublin.edges",
    # "converted_graphs/int/ia-infect-hyper.edges",
    # "converted_graphs/int/ia-reality.edges",
    # "converted_graphs/int/ia-wiki-Talk.edges",
    # "converted_graphs/rec/rec-amazon.edges",
    # "converted_graphs/ret/rt-retweet.edges",
    "converted_graphs/ret/rt-retweet-crawl.edges",
    # "converted_graphs/ret/rt-twitter-copen.edges",
    # "converted_graphs/sci/sc-ldoor.edges",
    # "converted_graphs/sci/sc-msdoor.edges",
    # "converted_graphs/sci/sc-nasasrb.edges",
    # "converted_graphs/sci/sc-pkustk11.edges",
    # "converted_graphs/sci/sc-pkustk13.edges",
    # "converted_graphs/sci/sc-pwtk.edges",
    # "converted_graphs/sci/sc-shipsec1.edges",
    # "converted_graphs/sci/sc-shipsec5.edges",
    # "converted_graphs/soc/soc-BlogCatalog.edges",
    # "converted_graphs/soc/soc-FourSquare.edges",
    # "converted_graphs/soc/soc-LiveMocha.edges",
    # "converted_graphs/soc/soc-brightkite.edges",
    # "converted_graphs/soc/soc-buzznet.edges",
    # "converted_graphs/soc/soc-delicious.edges",
    # "converted_graphs/soc/soc-digg.edges",
    # "converted_graphs/soc/soc-dolphins.edges",
    # "converted_graphs/soc/soc-douban.edges",
    # "converted_graphs/soc/soc-epinions.edges",
    # "converted_graphs/soc/soc-flickr.edges",
    # "converted_graphs/soc/soc-flixster.edges",
    # "converted_graphs/soc/soc-gowalla.edges",
    # "converted_graphs/soc/soc-karate.edges",
    # "converted_graphs/soc/soc-lastfm.edges",
    # "converted_graphs/soc/soc-livejournal.edges",
    # "converted_graphs/soc/soc-orkut.edges",
    # "converted_graphs/soc/soc-pokec.edges",
    # "converted_graphs/soc/soc-slashdot.edges",
    # "converted_graphs/soc/soc-twitter-follows.edges",
    # "converted_graphs/soc/soc-wiki-Vote.edges",
    # "converted_graphs/soc/soc-youtube.edges",
    # "converted_graphs/soc/soc-youtube-snap.edges",
    # "converted_graphs/tec/tech-RL-caida.edges",
    # "converted_graphs/tec/tech-WHOIS.edges",
    # "converted_graphs/tec/tech-as-caida2007.edges",
    # "converted_graphs/tec/tech-as-skitter.edges",
    # "converted_graphs/tec/tech-internet-as.edges",
    # "converted_graphs/tec/tech-p2p-gnutella.edges",
    # "converted_graphs/tec/tech-routers-rf.edges",
    # "converted_graphs/tem/scc_enron-only.edges",
    # "converted_graphs/tem/scc_fb-forum.edges",
    # "converted_graphs/tem/scc_fb-messages.edges",
    # "converted_graphs/tem/scc_infect-dublin.edges",
    # "converted_graphs/tem/scc_infect-hyper.edges",
    # "converted_graphs/tem/scc_reality.edges",
    # "converted_graphs/tem/scc_retweet.edges",
    # "converted_graphs/tem/scc_retweet-crawl.edges",
    # "converted_graphs/tem/scc_rt_alwefaq.edges",
    # "converted_graphs/tem/scc_rt_assad.edges",
    # "converted_graphs/tem/scc_rt_bahrain.edges",
    # "converted_graphs/tem/scc_rt_barackobama.edges",
    # "converted_graphs/tem/scc_rt_damascus.edges",
    # "converted_graphs/tem/scc_rt_dash.edges",
    # "converted_graphs/tem/scc_rt_gmanews.edges",
    # "converted_graphs/tem/scc_rt_gop.edges",
    # "converted_graphs/tem/scc_rt_http.edges",
    # "converted_graphs/tem/scc_rt_israel.edges",
    # "converted_graphs/tem/scc_rt_justinbieber.edges",
    # "converted_graphs/tem/scc_rt_ksa.edges",
    # "converted_graphs/tem/scc_rt_lebanon.edges",
    # "converted_graphs/tem/scc_rt_libya.edges",
    # "converted_graphs/tem/scc_rt_lolgop.edges",
    # "converted_graphs/tem/scc_rt_mittromney.edges",
    # "converted_graphs/tem/scc_rt_obama.edges",
    # "converted_graphs/tem/scc_rt_occupy.edges",
    # "converted_graphs/tem/scc_rt_occupywallstnyc.edges",
    # "converted_graphs/tem/scc_rt_oman.edges",
    # "converted_graphs/tem/scc_rt_onedirection.edges",
    # "converted_graphs/tem/scc_rt_p2.edges",
    # "converted_graphs/tem/scc_rt_qatif.edges",
    # "converted_graphs/tem/scc_rt_saudi.edges",
    # "converted_graphs/tem/scc_rt_tcot.edges",
    # "converted_graphs/tem/scc_rt_tlot.edges",
    # "converted_graphs/tem/scc_rt_uae.edges",
    # "converted_graphs/tem/scc_rt_voteonedirection.edges",
    # "converted_graphs/tem/scc_twitter-copen.edges",
    # "converted_graphs/web/web-BerkStan.edges",
    # "converted_graphs/web/web-arabic-2005.edges",
    # "converted_graphs/web/web-edu.edges",
    # "converted_graphs/web/web-google.edges",
    # "converted_graphs/web/web-indochina-2004.edges",
    # "converted_graphs/web/web-it-2004.edges",
    # "converted_graphs/web/web-polblogs.edges",
    # "converted_graphs/web/web-sk-2005.edges",
    # "converted_graphs/web/web-spam.edges",
    # "converted_graphs/web/web-uk-2005.edges",
    # "converted_graphs/web/web-webbase-2001.edges",
    # "converted_graphs/web/web-wikipedia2009.edges",
    # "Dataset/as-skitter.txt",
    # "Dataset/com-orkut.ungraph.txt",
    # "Dataset/wiki-Talk.txt"
    # "converted_graphs/Jami2.txt",
    # "converted_graphs/Jami5.txt",
    # "converted_graphs/Jami6.txt",
    # "Dataset/Last"
]

# CONFIGURATION OPTIONS - Choose your testing level:

# FOR QUICK TESTING - Use only small datasets (RECOMMENDED FOR TESTING)
# DATASET_PATHS = DATASET_PATHS[:4]  # Only small test datasets

# FOR MEDIUM TESTING - Include a few larger datasets  
# DATASET_PATHS = DATASET_PATHS[:8]  # Small + 4 brain networks

# FOR COMPREHENSIVE TESTING - Use all datasets (WARNING: May take hours)
DATASET_PATHS = DATASET_PATHS  # All 27 datasets

# Performance settings
MAX_WORKERS = min(12, len(ALGO_SCRIPTS))  # Use all cores but don't exceed algorithm count
COMPILATION_TIMEOUT = None  # No timeout - let compilation take as long as needed
EXECUTION_TIMEOUT = None   # No timeout - let algorithms run as long as needed
LIVE_UPDATE_INTERVAL = 60  # Update CSV every 60 seconds for production

OUTPUT_DIR = "outputs"
CSV_FILE = os.path.join(OUTPUT_DIR, "results.csv")
ERROR_CSV_FILE = os.path.join(OUTPUT_DIR, "errors.csv")

def parse_algorithm_output(output):
    """Parse algorithm output to extract structured data"""
    data = {
        'chromatic_number': None,
        'coloring_time': None,
        'total_time': None,
        'success': False,
        'error': None
    }
    
    try:
        # Extract chromatic number
        chromatic_match = re.search(r'Chromatic Number:\s*(\d+)', output)
        if chromatic_match:
            data['chromatic_number'] = int(chromatic_match.group(1))
        
        # Extract coloring time
        coloring_time_match = re.search(r'Time taken \(coloring\):\s*(\d+)\s*microseconds', output)
        if coloring_time_match:
            data['coloring_time'] = int(coloring_time_match.group(1))
        
        # Extract total time
        total_time_match = re.search(r'Time taken \(full\):\s*(\d+)\s*microseconds', output)
        if total_time_match:
            data['total_time'] = int(total_time_match.group(1))
        
        # Check if we got essential data
        if data['chromatic_number'] is not None and data['total_time'] is not None:
            data['success'] = True
    except Exception as e:
        data['error'] = str(e)
    
    return data

def compile_algorithm(algo_path):
    """Compile a C++ algorithm with robust error handling"""
    algo_name = Path(algo_path).stem
    executable = f"{algo_name}_exec"
    
    try:
        # Clean up any existing executable
        if os.path.exists(executable):
            os.remove(executable)
        
        # Compile with optimizations and error handling
        compile_cmd = ["g++", "-std=c++17", "-O3", "-march=native", "-DNDEBUG", algo_path, "-o", executable]
        
        # Run compilation with no timeout for production
        if COMPILATION_TIMEOUT is None:
            compile_result = subprocess.run(
                compile_cmd, 
                capture_output=True, 
                text=True
            )
        else:
            compile_result = subprocess.run(
                compile_cmd, 
                capture_output=True, 
                text=True, 
                timeout=COMPILATION_TIMEOUT
            )
        
        if compile_result.returncode == 0:
            return executable, None
        else:
            error_msg = f"Compilation failed: {compile_result.stderr}"
            print(f"❌ Compilation error for {algo_name}: {compile_result.stderr[:100]}...")
            return None, error_msg
            
    except subprocess.TimeoutExpired:
        # This should not occur since we removed timeout, but keeping for safety
        error_msg = f"Unexpected compilation timeout (timeout was disabled)"
        print(f"⏱️ Compilation timeout for {algo_name} (should not happen)")
        return None, error_msg
    except Exception as e:
        error_msg = f"Compilation exception: {str(e)}"
        print(f"💥 Compilation exception for {algo_name}: {str(e)}")
        return None, error_msg

def run_algorithm_on_dataset(algo_path, dataset_path, shared_results, lock):
    """Run a single algorithm on a dataset with comprehensive error handling"""
    algo_name = Path(algo_path).stem
    dataset_name = Path(dataset_path).stem
    start_time = time.time()
    
    result = {
        'algorithm': algo_name,
        'dataset': dataset_name,
        'raw_output': '',
        'parsed_data': {'success': False, 'error': None, 'compilation_time': 0, 'execution_time': 0},
        'timestamp': time.time()
    }
    
    try:
        # Step 1: Compile algorithm
        compile_start = time.time()
        executable, compile_error = compile_algorithm(algo_path)
        compile_time = time.time() - compile_start
        result['parsed_data']['compilation_time'] = compile_time
        
        if executable is None:
            result['raw_output'] = f"COMPILE ERROR: {compile_error}"
            result['parsed_data']['error'] = compile_error
            print(f"❌ {algo_name} on {dataset_name}: Compilation failed")
            return result
        
        # Step 2: Execute algorithm
        try:
            exec_start = time.time()
            run_cmd = [f"./{executable}", dataset_path]
            
            # Run with no timeout for production benchmarking
            if EXECUTION_TIMEOUT is None:
                run_result = subprocess.run(
                    run_cmd,
                    capture_output=True,
                    text=True,
                    cwd=os.getcwd()
                )
            else:
                run_result = subprocess.run(
                    run_cmd,
                    capture_output=True,
                    text=True,
                    timeout=EXECUTION_TIMEOUT,
                    cwd=os.getcwd()
                )
            
            exec_time = time.time() - exec_start
            result['parsed_data']['execution_time'] = exec_time
            
            # Capture all output
            raw_output = run_result.stdout + "\n" + run_result.stderr
            result['raw_output'] = raw_output
            
            # Parse the output
            if run_result.returncode == 0:
                parsed_data = parse_algorithm_output(raw_output)
                result['parsed_data'].update(parsed_data)
                
                if parsed_data['success']:
                    exec_minutes = exec_time / 60
                    if exec_minutes > 1:
                        print(f"✅ {algo_name} on {dataset_name}: {parsed_data.get('chromatic_number', 'N/A')} colors, {exec_minutes:.1f}m")
                    else:
                        print(f"✅ {algo_name} on {dataset_name}: {parsed_data.get('chromatic_number', 'N/A')} colors, {exec_time:.3f}s")
                else:
                    print(f"⚠️ {algo_name} on {dataset_name}: Execution completed but parsing failed")
            else:
                result['parsed_data']['error'] = f"Runtime error (exit code {run_result.returncode})"
                print(f"❌ {algo_name} on {dataset_name}: Runtime error (exit code {run_result.returncode})")
                
        except subprocess.TimeoutExpired:
            # This should not occur since we removed timeout, but keeping for safety
            result['parsed_data']['error'] = f"Unexpected timeout (timeout was disabled)"
            result['raw_output'] = f"UNEXPECTED TIMEOUT ERROR"
            print(f"⏱️ {algo_name} on {dataset_name}: Unexpected timeout (should not happen)")
            
        except Exception as e:
            result['parsed_data']['error'] = f"Execution exception: {str(e)}"
            result['raw_output'] = f"EXECUTION ERROR: {str(e)}"
            print(f"💥 {algo_name} on {dataset_name}: Execution exception: {str(e)}")
        
        # Step 3: Cleanup
        try:
            if executable and os.path.exists(executable):
                os.remove(executable)
        except Exception as e:
            print(f"⚠️ Failed to cleanup {executable}: {e}")
            
    except Exception as e:
        result['parsed_data']['error'] = f"Unexpected error: {str(e)}"
        result['raw_output'] = f"UNEXPECTED ERROR: {str(e)}"
        print(f"💥 {algo_name} on {dataset_name}: Unexpected error: {str(e)}")
    
    total_time = time.time() - start_time
    result['parsed_data']['total_wall_time'] = total_time
    
    # Thread-safe result storage
    with lock:
        shared_results.append(result)
    
    return result

def process_dataset_parallel(dataset_path, shared_results, lock):
    """Process a single dataset with all algorithms in parallel"""
    dataset_name = Path(dataset_path).stem
    
    print(f"\n🔄 Processing dataset: {dataset_name}")
    print(f"📊 Running {len(ALGO_SCRIPTS)} algorithms in parallel on {MAX_WORKERS} cores...")
    
    # Verify dataset exists
    if not os.path.exists(dataset_path):
        print(f"❌ Dataset not found: {dataset_path}")
        return
    
    dataset_start_time = time.time()
    
    # Run all algorithms on this dataset in parallel
    with ThreadPoolExecutor(max_workers=MAX_WORKERS) as executor:
        # Submit all algorithm jobs for this dataset
        future_to_algo = {
            executor.submit(run_algorithm_on_dataset, algo_path, dataset_path, shared_results, lock): algo_path
            for algo_path in ALGO_SCRIPTS
        }
        
        # Process completed jobs
        completed_count = 0
        for future in as_completed(future_to_algo):
            algo_path = future_to_algo[future]
            algo_name = Path(algo_path).stem
            
            try:
                result = future.result()
                completed_count += 1
                
                # Print progress
                progress = (completed_count / len(ALGO_SCRIPTS)) * 100
                print(f"⚡ [{progress:5.1f}%] {dataset_name}: {completed_count}/{len(ALGO_SCRIPTS)} algorithms completed")
                
            except Exception as e:
                print(f"💥 {algo_name} on {dataset_name}: Future exception: {str(e)}")
                # Create error result even if future failed
                error_result = {
                    'algorithm': algo_name,
                    'dataset': dataset_name,
                    'raw_output': f"FUTURE ERROR: {str(e)}",
                    'parsed_data': {'success': False, 'error': f"Future exception: {str(e)}"},
                    'timestamp': time.time()
                }
                with lock:
                    shared_results.append(error_result)
    
    dataset_time = time.time() - dataset_start_time
    print(f"✅ Dataset {dataset_name} completed in {dataset_time:.2f}s")
    print(f"📈 Average time per algorithm: {dataset_time/len(ALGO_SCRIPTS):.2f}s")
    
    return dataset_time

def write_csv_files(results):
    """Write results to CSV and errors to a separate CSV file"""
    os.makedirs(OUTPUT_DIR, exist_ok=True)

    successful_rows = []
    error_rows = []

    for result in results:
        data = result.get('parsed_data', {})
        algo = result.get('algorithm', '')
        dataset = result.get('dataset', '')
        timestamp = result.get('timestamp', '')

        if data.get('success'):
            successful_rows.append({
                'Algorithm': algo,
                'Dataset': dataset,
                'Chromatic Number': data.get('chromatic_number', ''),
                'Coloring Time (us)': data.get('coloring_time', ''),
                'Total Time (us)': data.get('total_time', ''),
                'Compilation Time (s)': f"{data.get('compilation_time', 0):.3f}",
                'Execution Time (s)': f"{data.get('execution_time', 0):.3f}",
                'Wall Time (s)': f"{data.get('total_wall_time', 0):.3f}",
                'Timestamp': timestamp,
            })
        else:
            error_rows.append({
                'Algorithm': algo,
                'Dataset': dataset,
                'Error': data.get('error', 'Unknown error'),
                'Raw Output': result.get('raw_output', '').replace('\n', ' | ').strip(),
                'Compilation Time (s)': f"{data.get('compilation_time', 0):.3f}",
                'Timestamp': timestamp,
            })

    # --- Write results CSV ---
    results_header = [
        'Algorithm', 'Dataset', 'Chromatic Number',
        'Coloring Time (us)', 'Total Time (us)',
        'Compilation Time (s)', 'Execution Time (s)',
        'Wall Time (s)', 'Timestamp',
    ]
    with open(CSV_FILE, 'w', newline='') as f:
        writer = csv.DictWriter(f, fieldnames=results_header)
        writer.writeheader()
        writer.writerows(successful_rows)

    # --- Write errors CSV ---
    errors_header = [
        'Algorithm', 'Dataset', 'Error',
        'Raw Output', 'Compilation Time (s)', 'Timestamp',
    ]
    with open(ERROR_CSV_FILE, 'w', newline='') as f:
        writer = csv.DictWriter(f, fieldnames=errors_header)
        writer.writeheader()
        writer.writerows(error_rows)

    print(f"   CSV updated: {len(successful_rows)} results -> {CSV_FILE}, {len(error_rows)} errors -> {ERROR_CSV_FILE}")
def live_csv_updater(shared_results, lock, stop_event):
    """Background thread to update CSV files in real-time"""
    last_update_time = 0
    
    while not stop_event.is_set():
        current_time = time.time()
        
        # Update every LIVE_UPDATE_INTERVAL seconds
        if current_time - last_update_time >= LIVE_UPDATE_INTERVAL:
            with lock:
                current_results = list(shared_results)
            if current_results:
                try:
                    write_csv_files(current_results)
                    last_update_time = current_time
                except Exception as e:
                    print(f"⚠️ CSV update error: {e}")
        
        time.sleep(0.5)  # Check every 0.5 seconds

def main():
    """Optimized main function for 12-core CPU with live updates - PRODUCTION MODE"""
    print("🚀 Starting PRODUCTION graph coloring algorithm benchmark...")
    print(f"💻 Detected {cpu_count()} CPU cores, using {MAX_WORKERS} workers")
    print(f"📊 Total combinations: {len(DATASET_PATHS)} datasets × {len(ALGO_SCRIPTS)} algorithms = {len(DATASET_PATHS) * len(ALGO_SCRIPTS)}")
    print(f"⚡ Strategy: Process datasets sequentially, algorithms in parallel")
    print(f"🔄 Live updates every {LIVE_UPDATE_INTERVAL}s")
    print(f"⏱️ PRODUCTION MODE: No execution time limits - algorithms can run as long as needed")
    print(f"🧠 Large datasets may take hours per algorithm - this is expected!")
    print(f"📈 Results CSV: {os.path.abspath(CSV_FILE)}")
    print(f"📈 Errors CSV:  {os.path.abspath(ERROR_CSV_FILE)}")
    print(f"⚠️  WARNING: This may take many hours to complete all {len(DATASET_PATHS)} datasets!")
    print(f"🛑 Press Ctrl+C to stop gracefully at any time")
    print()
    
    # Initialize shared data structures
    from multiprocessing import Manager
    manager = Manager()
    shared_results = manager.list()
    lock = manager.Lock()
    
    # Start live CSV updater in background
    stop_event = threading.Event()
    csv_updater = threading.Thread(
        target=live_csv_updater, 
        args=(shared_results, lock, stop_event),
        daemon=True
    )
    csv_updater.start()
    
    # Create initial CSV files
    write_csv_files([])
    print(f"📝 Live results updating to: {os.path.abspath(CSV_FILE)}")
    
    # Record start time
    benchmark_start = time.time()
    dataset_times = []
    
    try:
        # Process each dataset sequentially with parallel algorithm execution
        for i, dataset_path in enumerate(DATASET_PATHS, 1):
            print(f"\n{'='*80}")
            print(f"📁 DATASET {i}/{len(DATASET_PATHS)}: {dataset_path}")
            print(f"{'='*80}")
            
            dataset_time = process_dataset_parallel(dataset_path, shared_results, lock)
            dataset_times.append(dataset_time)
            
            # Show progress summary
            completed_datasets = i
            remaining_datasets = len(DATASET_PATHS) - i
            
            if dataset_times:
                avg_time_per_dataset = sum(dataset_times) / len(dataset_times)
                estimated_remaining_time = remaining_datasets * avg_time_per_dataset
                
                print(f"\n📊 PROGRESS SUMMARY:")
                print(f"   ✅ Datasets completed: {completed_datasets}/{len(DATASET_PATHS)}")
                print(f"   ⏱️ Average time per dataset: {avg_time_per_dataset:.2f}s")
                print(f"   🔮 Estimated remaining time: {estimated_remaining_time:.2f}s ({estimated_remaining_time/60:.1f}m)")
                print(f"   📈 Current results count: {len(shared_results)}")
    
    except KeyboardInterrupt:
        print("\n🛑 Benchmark interrupted by user")
    except Exception as e:
        print(f"\n💥 Unexpected error in main: {e}")
    finally:
        # Stop live updater
        stop_event.set()
        csv_updater.join(timeout=2)
        
        # Final statistics
        total_time = time.time() - benchmark_start
        with lock:
            final_results = list(shared_results)
        
        print(f"\n{'='*80}")
        print(f"🏁 BENCHMARK COMPLETED")
        print(f"{'='*80}")
        print(f"⏱️ Total time: {total_time:.2f}s ({total_time/60:.1f}m)")
        print(f"📊 Total results: {len(final_results)}")
        print(f"✅ Successful runs: {sum(1 for r in final_results if r['parsed_data'].get('success', False))}")
        print(f"❌ Failed runs: {sum(1 for r in final_results if not r['parsed_data'].get('success', False))}")
        
        if dataset_times:
            print(f"📈 Average time per dataset: {sum(dataset_times)/len(dataset_times):.2f}s")
            print(f"⚡ Fastest dataset: {min(dataset_times):.2f}s")
            print(f"🐌 Slowest dataset: {max(dataset_times):.2f}s")
        
        # Generate final CSV files
        try:
            write_csv_files(final_results)
            print(f"📝 Final results saved to: {CSV_FILE}")
            print(f"📝 Errors saved to: {ERROR_CSV_FILE}")
            
        except Exception as e:
            print(f"⚠️ Error generating final CSV: {e}")

def job_callback(result):
    """Legacy callback - not used in optimized version"""
    pass

if __name__ == "__main__":
    main()
