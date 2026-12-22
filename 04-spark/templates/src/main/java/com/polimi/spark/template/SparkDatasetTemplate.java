package com.polimi.spark.template;

import org.apache.spark.api.java.function.FilterFunction;
import org.apache.spark.api.java.function.MapFunction;
import org.apache.spark.sql.Dataset;
import org.apache.spark.sql.Encoders;
import org.apache.spark.sql.Row;
import org.apache.spark.sql.SparkSession;

import java.io.Serializable;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.Arrays;

/**
 * Lecture 2 (spark_02_batch.pdf) — Typed Dataset API Template.
 *
 * <p>Demonstrates:
 * <ul>
 *   <li>Defining a JavaBean POJO for typed {@code Dataset<T>} with {@link Encoders#bean(Class)}.</li>
 *   <li>Compile-time type safety and user-defined lambdas ({@code filter}, {@code map}).</li>
 *   <li>Switching freely between DataFrame ({@code Dataset<Row>}), typed {@code Dataset<Employee>}, and SQL.</li>
 * </ul>
 *
 * <p><b>Trade-off (slide 17)</b>: Typed Datasets catch field/type errors at compile time and allow arbitrary
 * user-defined lambdas, but lambdas are opaque to the Catalyst optimizer compared to declarative DataFrame/SQL calls.
 */
public class SparkDatasetTemplate {

    private static String resolveDataPath(String fileName) {
        for (String candidate : Arrays.asList(
                "data/" + fileName,
                "spark-lab-template/data/" + fileName,
                "spark/spark-lab-template/data/" + fileName)) {
            Path p = Paths.get(candidate);
            if (Files.exists(p)) {
                return p.toAbsolutePath().toString();
            }
        }
        return "data/" + fileName;
    }

    /** JavaBean required by {@link Encoders#bean(Class)}: public class, no-arg constructor, getters & setters. */
    public static class Employee implements Serializable {
        private String name;
        private long age;
        private String department;
        private long salary;

        public Employee() {}

        public String getName() { return name; }
        public void setName(String name) { this.name = name; }

        public long getAge() { return age; }
        public void setAge(long age) { this.age = age; }

        public String getDepartment() { return department; }
        public void setDepartment(String department) { this.department = department; }

        public long getSalary() { return salary; }
        public void setSalary(long salary) { this.salary = salary; }
    }

    public static void main(String[] args) {
        final String master = args.length > 0 ? args[0] : "local[4]";
        final String jsonPath = args.length > 1 ? args[1] : resolveDataPath("employees.json");

        SparkSession spark = SparkSession.builder()
                .appName("SparkDatasetTemplate")
                .master(master)
                .config("spark.driver.host", "127.0.0.1")
                .config("spark.driver.bindAddress", "127.0.0.1")
                .getOrCreate();

        spark.sparkContext().setLogLevel("WARN");

        try {
            // Read as DataFrame (Dataset<Row>) and convert to typed Dataset<Employee>
            Dataset<Row> rawDf = spark.read().json(jsonPath);
            Dataset<Employee> employees = rawDf.as(Encoders.bean(Employee.class));

            // Typed filter with lambda (checked at compile time)
            Dataset<Employee> seniorEngineers = employees.filter(
                    (FilterFunction<Employee>) e -> "Engineering".equals(e.getDepartment()) && e.getAge() >= 30
            );

            // Typed map producing Dataset<String> using Encoders.STRING()
            Dataset<String> summaries = seniorEngineers.map(
                    (MapFunction<Employee, String>) e -> e.getName() + " (" + e.getDepartment() + ", $" + e.getSalary() + ")",
                    Encoders.STRING()
            );

            System.out.println("=== Typed Dataset<String> output ===");
            summaries.show(false);
        } finally {
            spark.stop();
        }
    }
}
