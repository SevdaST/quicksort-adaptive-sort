// ================================================================
//  ADAPTIVE INTROSORT LIBRARY — adaptive_sort.cpp
//  Ders: Algorithm Analysis | Konu: The Anatomy of Quicksort
//  Referans: Hoare, C.A.R. (1962). "Quicksort". The Computer Journal.
//
//  Bu kütüphane; Quicksort (Hoare + Lomuto), Insertion Sort ve
//  Heap Sort algoritmalarını partition boyutu ve özyineleme
//  derinliğine göre dinamik olarak birleştiren adaptif bir
//  sıralama sistemi sunar. std::sort / Introsort mantığıyla örtüşür.
//
//  This library implements an adaptive sorting system that
//  dynamically combines Quicksort (Hoare + Lomuto), Insertion Sort,
//  and Heap Sort based on partition size and recursion depth,
//  mirroring the logic of std::sort / Introsort.
// ================================================================

// ----------------------------------------------------------------
// BAŞLIK DOSYALARI / HEADER INCLUDES
//   iostream  → konsol çıktısı / console output
//   vector    → dinamik dizi yapısı / dynamic array
//   algorithm → std::sort, std::swap, std::reverse vb. yardımcılar
//   chrono    → yüksek çözünürlüklü zamanlayıcı / high-res timer
//   random    → rastgele sayı üreteci / random number generator
//   fstream   → CSV dosyasına yazma / write to CSV file
//   iomanip   → setw, setprecision ile biçimli çıktı / formatted output
//   numeric   → std::iota ile ardışık sayı üretme / sequential fill
// ----------------------------------------------------------------
#include <iostream>   // cout, cin — console input/output
#include <vector>     // std::vector — dynamic array
#include <algorithm>  // std::sort, std::swap, std::reverse, std::generate
#include <chrono>     // high_resolution_clock — measuring time in milliseconds
#include <random>     // mt19937, uniform_int_distribution — random number generation
#include <fstream>    // ofstream — writing results to CSV file
#include <string>     // std::string — text handling for labels and filenames
#include <cassert>    // assert() — basic runtime checks (debugging)
#include <iomanip>    // setw, setprecision, fixed — formatted console output
#include <numeric>    // std::iota — fills a range with sequential values (0,1,2...)

// ================================================================
//  GLOBAL SABİTLER / GLOBAL CONSTANTS
// ================================================================

// INSERTION_SORT_THRESHOLD:
//   Bir alt dizinin boyutu bu eşiğin altına düştüğünde Quicksort
//   yerine Insertion Sort kullanılır. 16, Sedgewick'in deneysel
//   çalışmalarına dayanan yaygın kabul görmüş bir değerdir.
//   Küçük dizilerde önbellek (cache) dostu erişim örüntüsü nedeniyle
//   Insertion Sort, Quicksort'tan daha hızlıdır.
//
//   When a subarray size drops below this threshold, Insertion Sort
//   is used instead of Quicksort. 16 is empirically well-supported
//   (Sedgewick). For tiny arrays, cache-friendly sequential access
//   makes Insertion Sort faster than Quicksort.
static const int INSERTION_SORT_THRESHOLD = 16;

// MAX_DEPTH_FACTOR:
//   Özyineleme derinlik limitini belirlemek için kullanılır:
//     depth_limit = MAX_DEPTH_FACTOR * floor(log2(n))
//   n = 1.000.000 için bu değer ~40'tır.
//   Limit aşıldığında Heap Sort devreye girerek O(n log n)
//   garantisini korur ve yığın taşmasını (stack overflow) önler.
//
//   Used to compute the recursion depth limit:
//     depth_limit = MAX_DEPTH_FACTOR * floor(log2(n))
//   For n = 1,000,000 this yields ~40. When exceeded, Heap Sort
//   takes over to maintain the O(n log n) guarantee and prevent
//   stack overflow.
static const int MAX_DEPTH_FACTOR = 2;


// ================================================================
//  1. INSERTION SORT
//     Zaman karmaşıklığı / Time complexity : Ω(n) best, O(n²) worst
//     Alan karmaşıklığı  / Space complexity: O(1) in-place
//
//     Küçük diziler (n ≤ 16) için ana algoritma olarak kullanılır.
//     Sıralı veya neredeyse sıralı dizilerde mükemmel performans
//     gösterir. std::move ile gereksiz kopya işlemleri önlenir.
//
//     Used as the primary algorithm for small arrays (n ≤ 16).
//     Excellent on nearly-sorted data. Uses std::move to avoid
//     unnecessary copies (important for non-trivial types T).
// ================================================================
template<typename T>
void insertion_sort(std::vector<T>& arr, int lo, int hi) {
    // lo+1'den başlıyoruz çünkü tek elemanlı dizi zaten sıralıdır.
    // We start from lo+1 because a single element is trivially sorted.
    for (int i = lo + 1; i <= hi; ++i) {

        // Geçerli elemanı anahtar olarak al; yerleşeceği konumu bul.
        // Take the current element as key; find its correct position.
        T key = std::move(arr[i]);
        int j = i - 1;

        // Anahtar değerden büyük elemanları bir sağa kaydır.
        // Shift elements greater than key one position to the right.
        while (j >= lo && arr[j] > key) {
            arr[j + 1] = std::move(arr[j]);
            --j;
        }

        // Anahtarı doğru konumuna yerleştir.
        // Place the key into its correct position.
        arr[j + 1] = std::move(key);
    }
}


// ================================================================
//  2. HEAP SORT — ALT YORDAMLAR / HELPER FUNCTIONS
//     Zaman karmaşıklığı / Time complexity : Θ(n log n) her durumda
//     Alan karmaşıklığı  / Space complexity: O(1) in-place
//
//     Heap Sort yalnızca özyineleme derinliği limiti aşıldığında
//     devreye girer (güvenlik ağı / safety net). O(n²) en kötü
//     durumunu tamamen ortadan kaldırır.
//
//     Heap Sort is only invoked when the recursion depth limit is
//     exceeded (safety net). It eliminates the O(n²) worst case.
// ================================================================

// sift_down:
//   Max-heap özelliğini korumak için root düğümünü aşağı iter.
//   root: itmek istediğimiz düğümün sıfır-tabanlı indeksi
//   end : heap'in son geçerli indeksi
//
//   Pushes the root node downward to restore the max-heap property.
//   root: zero-based index of the node to sift down
//   end : last valid index of the heap
template<typename T>
void sift_down(std::vector<T>& arr, int root, int end) {
    while (true) {
        // Sol çocuğun indeksini hesapla: 2*root + 1
        // Compute left child index: 2*root + 1
        int child = 2 * root + 1;

        // Çocuk yoksa dur (yaprak düğüm).
        // No children → we've reached a leaf node, stop.
        if (child > end) break;

        // İki çocuk varsa daha büyük olanı seç.
        // If there are two children, pick the larger one.
        if (child + 1 <= end && arr[child] < arr[child + 1]) ++child;

        // Root zaten çocuğundan büyük/eşit ise heap özelliği sağlanmış.
        // If root ≥ largest child, heap property is satisfied.
        if (arr[root] >= arr[child]) break;

        // Çocuk daha büyükse yer değiştir ve bir seviye aşağı in.
        // Child is larger → swap and continue downward.
        std::swap(arr[root], arr[child]);
        root = child;
    }
}

// heap_sort:
//   İki aşama:
//     1) Diziyi max-heap'e dönüştür (heapify) — O(n)
//     2) Kökü (max) dizinin sonuna taşı, heap'i küçült, tekrarla — O(n log n)
//
//   Two phases:
//     1) Convert subarray to max-heap (heapify) — O(n)
//     2) Repeatedly extract max to the end and re-heapify — O(n log n)
template<typename T>
void heap_sort(std::vector<T>& arr, int lo, int hi) {
    // Alt diziyi kopyala; sıfır-tabanlı indekslerle çalışmak için.
    // Copy the subarray so we can work with zero-based indices cleanly.
    std::vector<T> sub(arr.begin() + lo, arr.begin() + hi + 1);
    int sz = (int)sub.size();

    // AŞAMA 1: Max-heap oluştur.
    // İlk heapify noktası sz/2 - 1'dir (son dahili düğüm / last internal node).
    // PHASE 1: Build max-heap.
    // Start heapifying from the last internal node (sz/2 - 1).
    for (int i = sz / 2 - 1; i >= 0; --i)
        sift_down(sub, i, sz - 1);

    // AŞAMA 2: Elemanları sırayla çıkar.
    // Her adımda kök (en büyük eleman) dizinin sonuyla yer değiştirir,
    // ardından azalan heap üzerinde sift_down uygulanır.
    // PHASE 2: Extract elements one by one.
    // Each iteration: swap root (max) with last unsorted element,
    // shrink heap by one, then restore heap property.
    for (int i = sz - 1; i > 0; --i) {
        std::swap(sub[0], sub[i]); // max'ı sona taşı / move max to end
        sift_down(sub, 0, i - 1); // heap'i yeniden düzenle / re-heapify
    }

    // Sıralanmış alt diziyi orijinal diziye geri yaz.
    // Write the sorted subarray back into the original array.
    for (int i = 0; i < sz; ++i)
        arr[lo + i] = std::move(sub[i]);
}


// ================================================================
//  3. HOARE PARTITION — Orijinal 1962 Şeması
//     Hoare, C.A.R. (1962). "Quicksort". The Computer Journal.
//
//     Hoare şeması iki gösterici (i, j) kullanır; içe doğru
//     ilerler ve pivot etrafında elemanları yeniden düzenler.
//     Ortalama n/6 swap yapar — Lomuto'nun n/3'ünden daha verimli.
//     Pivot'un kesin konumunu DÖNDÜRMEZ; sadece bölüm indeksini döndürür.
//
//     Uses two pointers moving inward to partition around the pivot.
//     Averages n/6 swaps — more efficient than Lomuto's n/3.
//     Does NOT return the pivot's exact position; returns partition index j.
// ================================================================

// median_of_three:
//   arr[lo], arr[mid], arr[hi] arasından medyanı bulur ve pivot
//   olarak hi-1 konumuna yerleştirir (Sedgewick trick).
//   Bu sayede en kötü durum (sıralı/ters-sıralı dizi) olasılığı
//   dramatik biçimde azalır.
//
//   Finds the median of arr[lo], arr[mid], arr[hi] and places it
//   at position hi-1 as the pivot (Sedgewick trick).
//   Dramatically reduces the probability of worst-case O(n²) behavior
//   on sorted or reverse-sorted inputs.
template<typename T>
int median_of_three(std::vector<T>& arr, int lo, int hi) {
    // Orta indeksi hesapla (taşma güvenli yöntem).
    // Compute middle index (overflow-safe).
    int mid = lo + (hi - lo) / 2;

    // Üç elemanı aralarında sırala: arr[lo] ≤ arr[mid] ≤ arr[hi]
    // Sort the three elements in-place: arr[lo] ≤ arr[mid] ≤ arr[hi]
    if (arr[lo]  > arr[mid]) std::swap(arr[lo],  arr[mid]);
    if (arr[lo]  > arr[hi])  std::swap(arr[lo],  arr[hi]);
    if (arr[mid] > arr[hi])  std::swap(arr[mid], arr[hi]);

    // Medyan (arr[mid]) pivot olarak hi-1'e taşı.
    // arr[lo] ve arr[hi] zaten doğru tarafta olduğundan
    // partition döngüsünün bunları sınır kontrolü için
    // sentry (koruyucu) olarak kullanmasına izin verir.
    // Move median to hi-1 as pivot.
    // arr[lo] and arr[hi] are already on the correct side,
    // serving as sentinels for the partition loop's boundary checks.
    std::swap(arr[mid], arr[hi - 1]);
    return hi - 1; // pivot'un yeni konumu / pivot's new position
}

// hoare_partition:
//   Pivot etrafında diziyi ikiye böler.
//   Dönen j: sol taraf arr[lo..j] ≤ pivot, sağ taraf arr[j+1..hi] ≥ pivot
//   (pivot'un kendisi bu iki tarafın herhangi birinde olabilir)
//
//   Partitions the array around the pivot.
//   Returns j such that arr[lo..j] ≤ pivot and arr[j+1..hi] ≥ pivot
//   (the pivot itself may end up on either side — Hoare's key characteristic)
template<typename T>
int hoare_partition(std::vector<T>& arr, int lo, int hi) {
    // Median-of-three ile pivot seç ve konumlandır.
    // Select and place the pivot using median-of-three.
    int pivot_idx = median_of_three(arr, lo, hi);
    T pivot = arr[pivot_idx];

    // i soldan, j sağdan başlar; birbirlerine doğru ilerlerler.
    // i starts just before lo, j just after hi; they move inward.
    int i = lo - 1, j = hi + 1;

    while (true) {
        // i'yi sağa ilerlet: pivot'tan küçük elemanları atla.
        // Advance i right: skip elements already less than pivot.
        do { ++i; } while (arr[i] < pivot);

        // j'yi sola ilerlet: pivot'tan büyük elemanları atla.
        // Advance j left: skip elements already greater than pivot.
        do { --j; } while (arr[j] > pivot);

        // Göstericiler kesişti mi? Bölüm tamamlandı.
        // Pointers have crossed → partition is complete.
        if (i >= j) return j;

        // Yanlış taraftaki iki elemanı yer değiştir.
        // Swap the two out-of-place elements.
        std::swap(arr[i], arr[j]);
    }
}


// ================================================================
//  4. LOMUTO PARTITION — Karşılaştırma Amacıyla / For Comparison
//     Hoare'dan daha basit implementasyon ama daha yüksek swap maliyeti.
//     Pivot daima son eleman; kesin konumu döndürür.
//     Tüm-aynı elemanlı dizilerde O(n²)'ye düşer (Hoare düşmez).
//
//     Simpler to implement than Hoare but higher swap cost (~n/3 vs n/6).
//     Pivot is always the last element; returns its exact final position.
//     Degrades to O(n²) on all-equal arrays (Hoare does not).
// ================================================================
template<typename T>
int lomuto_partition(std::vector<T>& arr, int lo, int hi) {
    // Median-of-three: medyanı hi'a yerleştir (Lomuto için son eleman pivot).
    // Median-of-three: place median at hi (Lomuto uses last element as pivot).
    int mid = lo + (hi - lo) / 2;
    if (arr[mid] < arr[lo]) std::swap(arr[mid], arr[lo]);
    if (arr[hi]  < arr[lo]) std::swap(arr[hi],  arr[lo]);
    if (arr[mid] < arr[hi]) std::swap(arr[mid], arr[hi]);

    // Pivot olarak son elemanı al.
    // Take the last element as pivot.
    T pivot = arr[hi];

    // i: pivot'tan küçük/eşit elemanların bölgesinin son indeksi.
    // i: boundary of the region with elements ≤ pivot.
    int i = lo - 1;

    for (int j = lo; j < hi; ++j) {
        // arr[j] pivot'tan küçük/eşitse sol bölgeye taşı.
        // If arr[j] ≤ pivot, move it into the left region.
        if (arr[j] <= pivot)
            std::swap(arr[++i], arr[j]);
    }

    // Pivot'u doğru konumuna yerleştir ve indeksini döndür.
    // Place pivot in its correct sorted position and return its index.
    std::swap(arr[i + 1], arr[hi]);
    return i + 1;
    // NOT / NOTE: Bu projede adaptive_sort Hoare kullanır.
    // Lomuto karşılaştırma ve eğitim amacıyla buradadır.
    // In this project, adaptive_sort uses Hoare.
    // Lomuto is included here for comparison and educational purposes.
}


// ================================================================
//  5. INTROSORT — Adaptif Çekirdek / Adaptive Core
//     Musser, D.R. (1997). "Introspective Sorting and Selection Algorithms."
//
//     Üç algoritmanın akıllı birleşimi:
//       • Dizi büyükse ve derinlik yeterliyse → Quicksort (Hoare)
//       • Derinlik limiti doluysa             → Heap Sort  (güvenlik ağı)
//       • Dizi küçükse (≤16)                 → Insertion Sort
//
//     Smart combination of three algorithms:
//       • Array large enough, depth remaining → Quicksort (Hoare)
//       • Depth limit exhausted              → Heap Sort (safety net)
//       • Array small (≤16)                  → Insertion Sort
// ================================================================

// introsort_impl:
//   Özyinelemeli (recursive) olmakla birlikte kuyruk çağrısı
//   optimizasyonu (tail-call optimization) ile sol alt dizi için
//   while döngüsü kullanır; bu yığın derinliğini O(n)'den O(log n)'e
//   düşürür ve yığın taşmasını (stack overflow) önler.
//
//   Although recursive, uses tail-call optimization: the left
//   subarray is handled by iterating (hi = p) instead of recursing.
//   This reduces stack depth from O(n) to O(log n), preventing
//   stack overflow on large inputs.
template<typename T>
void introsort_impl(std::vector<T>& arr, int lo, int hi, int depth_limit) {

    // Dizi yeterince küçük olana kadar döngüde kal.
    // Keep looping until the subarray is small enough for insertion sort.
    while (hi - lo > INSERTION_SORT_THRESHOLD) {

        // Derinlik limiti tükendi → Heap Sort'a geç (O(n log n) garantisi).
        // Depth limit exhausted → fall back to Heap Sort (O(n log n) guarantee).
        if (depth_limit == 0) {
            heap_sort(arr, lo, hi);
            return;
        }

        // Her bölümlemede derinlik sayacını bir azalt.
        // Decrement depth counter with each partition step.
        --depth_limit;

        // Hoare partition ile diziyi böl; bölüm indeksini al.
        // Partition with Hoare scheme; get the split index.
        int p = hoare_partition(arr, lo, hi);

        // SAĞ alt diziyi özyinelemeli çöz (küçük taraf).
        // Recursively sort RIGHT subarray (typically the smaller side).
        introsort_impl(arr, p + 1, hi, depth_limit);

        // SOL alt diziyi döngü ile çöz (kuyruk çağrısı optimizasyonu).
        // Handle LEFT subarray iteratively (tail-call optimization).
        hi = p;
    }

    // Küçük alt diziler için Insertion Sort: O(n) önbellek dostu erişim.
    // Use Insertion Sort for small subarrays: O(n) cache-friendly access.
    insertion_sort(arr, lo, hi);
}

// adaptive_sort:
//   Kullanıcıya açık ana API fonksiyonu.
//   Derinlik limitini n'den hesaplar ve Introsort'u başlatır.
//
//   Public-facing entry point.
//   Computes depth limit from n and launches the Introsort engine.
template<typename T>
void adaptive_sort(std::vector<T>& arr) {
    // 0 veya 1 elemanlı dizi zaten sıralıdır.
    // Arrays of size 0 or 1 are trivially sorted.
    if (arr.size() < 2) return;

    int n = (int)arr.size();

    // Derinlik limiti = 2 * floor(log2(n))
    // n=1.000.000 için ≈ 40 seviye — yeterince derin, yığın taşması yok.
    // depth_limit = 2 * floor(log2(n))
    // For n=1,000,000 ≈ 40 levels — deep enough, no stack overflow risk.
    int depth = MAX_DEPTH_FACTOR * static_cast<int>(std::log2(n));

    introsort_impl(arr, 0, n - 1, depth);
}


// ================================================================
//  6. BENCHMARK ALTYAPISI / BENCHMARKING HARNESS
//     1.000.000 elemanlı 4 farklı veri kümesi üzerinde
//     adaptive_sort ile std::sort karşılaştırır.
//
//     Compares adaptive_sort against std::sort on 4 datasets
//     of 1,000,000 elements each.
// ================================================================

// Milisaniye türü için kısaltma / Alias for milliseconds
using ms = std::chrono::duration<double, std::milli>;

// BenchResult: Tek bir benchmark çalışmasının sonuçlarını tutar.
// BenchResult: Holds the result of a single benchmark run.
struct BenchResult {
    std::string label;    // Algoritma adı / algorithm name
    std::string dataset;  // Veri kümesi türü / dataset type
    double time_ms;       // Geçen süre (ms) / elapsed time in ms
    bool   correct;       // std::sort ile doğrulama / verified against std::sort
};

// ----------------------------------------------------------------
// VERİ KÜMESİ ÜRETEÇLERİ / DATASET GENERATORS
//   seed=42 ile tekrarlanabilir sonuçlar sağlanır.
//   seed=42 ensures reproducible benchmark results.
// ----------------------------------------------------------------

// make_random: Mersenne Twister ile [0, 1.000.000] aralığında rastgele dizi.
// make_random: Uniformly distributed random integers via Mersenne Twister.
std::vector<int> make_random(int n) {
    std::mt19937 rng(42); // sabit tohum / fixed seed for reproducibility
    std::uniform_int_distribution<int> dist(0, 1'000'000);
    std::vector<int> v(n);
    std::generate(v.begin(), v.end(), [&]{ return dist(rng); });
    return v;
}

// make_sorted: 0'dan n-1'e kadar artan sıralı dizi.
//   Bu veri kümesi vanilla Quicksort'u O(n²)'ye düşürür;
//   bizim Introsort'umuz hâlâ hızlı kalmalıdır.
//
// make_sorted: Ascending sequence 0..n-1.
//   This kills vanilla Quicksort (O(n²)); our Introsort should stay fast.
std::vector<int> make_sorted(int n) {
    std::vector<int> v(n);
    std::iota(v.begin(), v.end(), 0); // 0, 1, 2, ..., n-1
    return v;
}

// make_reverse: Azalan sıralı dizi.
//   Sıralı dizi kadar tehlikeli; pivot seçimi zayıfsa yıkıcıdır.
//
// make_reverse: Descending sequence n-1..0.
//   As dangerous as sorted; catastrophic with poor pivot selection.
std::vector<int> make_reverse(int n) {
    auto v = make_sorted(n);
    std::reverse(v.begin(), v.end());
    return v;
}

// make_partial: İlk yarı sıralı, ikinci yarı rastgele.
//   Gerçek dünya verilerini simüle eder (log dosyaları vb.).
//
// make_partial: First half sorted, second half random.
//   Simulates real-world data (e.g., partially-processed log files).
std::vector<int> make_partial(int n) {
    auto v = make_random(n);
    // İlk yarıyı sırala, ikinci yarıyı rastgele bırak.
    // Sort first half, leave second half untouched (random).
    std::sort(v.begin(), v.begin() + n / 2);
    return v;
}


// ----------------------------------------------------------------
// benchmark:
//   Verilen sıralama fonksiyonunu veri kümesi üzerinde çalıştırır,
//   süreyi ölçer ve sonucu std::sort ile doğrular.
//
//   Runs the given sort function on a dataset, measures elapsed
//   time, and validates correctness against std::sort.
//
//   Parametreler / Parameters:
//     label       : Çıktıda görünecek algoritma adı
//                   Algorithm name for display
//     dataset_name: Veri kümesi türü ("Random" vb.)
//                   Dataset type name ("Random" etc.)
//     data        : Sıralanacak dizinin KOPYASI (orijinal değişmez)
//                   COPY of the array to sort (original unchanged)
//     sortfn      : Sıralama fonksiyonu (lambda veya fonksiyon)
//                   Sort function (lambda or function pointer)
// ----------------------------------------------------------------
template<typename SortFn>
BenchResult benchmark(const std::string& label,
                      const std::string& dataset_name,
                      std::vector<int> data,
                      SortFn sortfn) {
    // Referans: std::sort ile beklenen doğru sonucu önceden hesapla.
    // Reference: pre-compute the expected correct result via std::sort.
    auto ref = data;
    std::sort(ref.begin(), ref.end());

    // Zamanlayıcıyı başlat ve sıralama fonksiyonunu çalıştır.
    // Start the high-resolution timer and run the sort.
    auto start = std::chrono::high_resolution_clock::now();
    sortfn(data);
    auto end = std::chrono::high_resolution_clock::now();

    // Süreyi hesapla ve doğruluğu kontrol et.
    // Compute elapsed time and verify correctness.
    return {
        label,
        dataset_name,
        std::chrono::duration_cast<ms>(end - start).count(),
        data == ref  // true ise sıralama doğru / true means sort is correct
    };
}


// ================================================================
//  MAIN — PROGRAM GİRİŞ NOKTASI / PROGRAM ENTRY POINT
// ================================================================
int main() {
    // Test boyutu: 1 milyon eleman
    // Test size: 1 million elements
    const int N = 1'000'000;

    // ---- Veri kümelerini oluştur / Build all datasets ----
    // Her veri kümesi farklı Quicksort senaryosunu temsil eder.
    // Each dataset represents a different Quicksort scenario.
    std::vector<std::pair<std::string, std::vector<int>>> datasets = {
        { "Random",           make_random(N)  }, // Ortalama durum / Average case
        { "Sorted",           make_sorted(N)  }, // Vanilla QS için en kötü / Worst for vanilla QS
        { "Reverse-Sorted",   make_reverse(N) }, // Vanilla QS için yıkıcı / Devastating for vanilla QS
        { "Partially-Sorted", make_partial(N) }, // Gerçek dünya / Real-world scenario
    };

    std::vector<BenchResult> results;

    // ---- Her veri kümesini her iki algoritmayla test et ----
    // ---- Test each dataset with both algorithms ----
    for (auto& [name, base_data] : datasets) {

        // Kendi Introsort implementasyonumuzu test et.
        // Benchmark our custom Introsort implementation.
        results.push_back(benchmark(
            "Adaptive Introsort (Hoare)", name, base_data,
            [](std::vector<int>& v){ adaptive_sort(v); }
        ));

        // Karşılaştırma için stdlib std::sort'u test et.
        // Benchmark the standard library std::sort as baseline.
        results.push_back(benchmark(
            "std::sort (stdlib)", name, base_data,
            [](std::vector<int>& v){ std::sort(v.begin(), v.end()); }
        ));
    }

    // ---- Sonuçları konsola tablo olarak yazdır ----
    // ---- Print results to console as a formatted table ----
    std::cout << std::left
              << std::setw(38) << "Algorithm"
              << std::setw(20) << "Dataset"
              << std::setw(12) << "Time(ms)"
              << "OK?\n"
              << std::string(72, '-') << "\n";

    for (auto& r : results) {
        std::cout << std::setw(38) << r.label
                  << std::setw(20) << r.dataset
                  << std::setw(12) << std::fixed
                  << std::setprecision(2) << r.time_ms
                  << (r.correct ? "✓" : "✗ YANLIS/WRONG") << "\n";
    }

    // ---- Sonuçları CSV dosyasına kaydet (grafik için) ----
    // ---- Save results to CSV file (for plotting/reporting) ----
    std::ofstream csv("benchmark_results.csv");
    csv << "Algorithm,Dataset,Time_ms,Correct\n";
    for (auto& r : results)
        csv << r.label << "," << r.dataset << ","
            << r.time_ms << "," << r.correct << "\n";

    std::cout << "\nSonuclar kaydedildi / Results written to: benchmark_results.csv\n";
    return 0;
}
