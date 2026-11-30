# Apache Spark Practice Workspace (`spark-practice`)

Cartella organizzata per anno, ciascuna con il proprio modulo Maven, i dataset originali, le slide e il file Java originale.

---

## 📁 Cartelle per Anno

| Anno | Cartella | File Java (originale) | Input | Slide |
| :--- | :--- | :--- | :--- | :--- |
| **2022** | [`2022/`](./2022/) | [`Cities.java`](./2022/src/main/java/it/polimi/nsds/spark/lab/cities/Cities.java) | [`2022/files/cities/`](./2022/files/cities/) | [`NSDS26_spark_lab.pdf`](./2022/slides/NSDS26_spark_lab.pdf) (slide 5–7) |
| **2023** | [`2023/`](./2023/) | [`SparkGroupXX.java`](./2023/src/main/java/it/polimi/nsds/spark/SparkGroupXX.java) | [`2023/files/`](./2023/files/) | [`NSDS23_spark_eval.pdf`](./2023/slides/NSDS23_spark_eval.pdf) |
| **2024** | [`2024/`](./2024/) | [`WebAccessAnalysisGroupXX.java`](./2024/src/main/java/it/polimi/nsds/eval/WebAccessAnalysisGroupXX.java) | [`2024/input/web_access_log.csv`](./2024/input/web_access_log.csv) | [`NSDS24_spark_eval.pdf`](./2024/slides/NSDS24_spark_eval.pdf) |
| **2025** | [`2025/`](./2025/) | [`ProductAnalyticsXX.java`](./2025/src/main/java/it/polimi/nsds/eval/ProductAnalyticsXX.java) | [`2025/input/`](./2025/input/) | [`NSDS25_spark_eval.pdf`](./2025/slides/NSDS25_spark_eval.pdf) |

---

## ▶️ Esecuzione Rapida (PowerShell dalla root del repo)

```powershell
# Eval 2022 (Cities)
.\spark\run-spark.ps1 -Module 2022 -MainClass it.polimi.nsds.spark.lab.cities.Cities

# Eval 2023 (Courses, Profs & Videos)
.\spark\run-spark.ps1 -Module 2023 -MainClass it.polimi.nsds.spark.SparkGroupXX

# Eval 2024 (Web Access Analysis)
.\spark\run-spark.ps1 -Module 2024 -MainClass it.polimi.nsds.eval.WebAccessAnalysisGroupXX

# Eval 2025 (ProductAnalytics)
.\spark\run-spark.ps1 -Module 2025 -MainClass it.polimi.nsds.eval.ProductAnalyticsXX
```
