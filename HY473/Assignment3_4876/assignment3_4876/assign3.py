import numpy as np
import pandas as pd
import matplotlib.pyplot as plt
from scipy.stats import norm

dataA = pd.read_csv("dataA_MLE.csv", header=None).values # Load dataset

# Split features and labels
X = dataA[:, :2]
y = dataA[:, 2].astype(int)


def estimate_mean_covariance(samples): #Estimates the mean vector and covariance matrix of given samples from scratch

    N = samples.shape[0]
    d = samples.shape[1]

    mean = np.zeros(d)# Mean vector
    for i in range(N):
        mean += samples[i]
    mean = mean / N
    covariance = np.zeros((d, d))# Covariance matrix
    for i in range(N):
        diff = samples[i] - mean
        covariance += np.outer(diff, diff)

    covariance = covariance / N
    return mean, covariance

class_params = {}

for class_label in [0, 1, 2]:
    class_samples = X[y == class_label]
    mean, covariance = estimate_mean_covariance(class_samples)
    class_params[class_label] = (mean, covariance)
    print(f"Class {class_label}")  #prints
    print("Mean:")
    print(mean)
    print("Covariance matrix:")
    print(covariance)
    print()


def gaussian_2d_pdf(grid_points, mean, covariance): #Computes the 2D Gaussian PDF from scratch for a set of grid points
    d = 2
    det_cov = np.linalg.det(covariance)
    inv_cov = np.linalg.inv(covariance)
    constant = 1 / (((2 * np.pi) ** (d / 2)) * (det_cov ** 0.5))
    pdf_values = np.zeros(grid_points.shape[0])
    for i in range(grid_points.shape[0]):
        diff = grid_points[i] - mean
        exponent = -0.5 * diff.T @ inv_cov @ diff
        pdf_values[i] = constant * np.exp(exponent)
    return pdf_values



x1_min, x1_max = X[:, 0].min() - 1, X[:, 0].max() + 1 # Create grid for 3D plotting
x2_min, x2_max = X[:, 1].min() - 1, X[:, 1].max() + 1
x1 = np.linspace(x1_min, x1_max, 100)
x2 = np.linspace(x2_min, x2_max, 100)
X1_grid, X2_grid = np.meshgrid(x1, x2)
grid_points = np.column_stack((X1_grid.ravel(), X2_grid.ravel()))
fig = plt.figure(figsize=(12, 8)) # Plot distributions
ax = fig.add_subplot(111, projection="3d")

for class_label in [0, 1, 2]:
    mean, covariance = class_params[class_label]
    Z = gaussian_2d_pdf(grid_points, mean, covariance)
    Z = Z.reshape(X1_grid.shape)
    ax.plot_surface(
        X1_grid,
        X2_grid,
        Z,
        alpha=0.5,
        linewidth=0
    )
ax.set_title("2D Gaussian Distributions for the 3 classes")
ax.set_xlabel("Feature 1")
ax.set_ylabel("Feature 2")
ax.set_zlabel("Probability Density")

plt.show()

dataB = pd.read_csv("dataB_Parzen.csv").values[:, 0]# load dataset


def hypercube_window(u): # hypercube window function for 1D data returns 1 if u is inside the window otherwise 0
    if abs(u) <= 0.5:
        return 1
    return 0


def gaussian_window(u): # gaussian kernel window function for 1D data
    return (1 / np.sqrt(2 * np.pi)) * np.exp(-0.5 * (u ** 2))


def window_function(xi, c, h, kernel_type): # applies the selected window function to point xi with center c and width h
    u = (xi - c) / h
    if kernel_type == "hypercube":
        return hypercube_window(u)
    elif kernel_type == "gaussian":
        return gaussian_window(u)
    else:
        raise ValueError("Kernel type must be 'hypercube' or 'gaussian'.")


def parzen_density(data, x, h, kernel_type): # estimates the likelihood of point x using PW
    N = len(data)
    total = 0
    for xi in data:
        total += window_function(xi, x, h, kernel_type)

    likelihood = total / (N * h)
    return likelihood

plt.figure(figsize=(8, 5))# histogram of the data
plt.hist(dataB, bins=30, density=True, edgecolor="black")
plt.title("Histogram of dataB_Parzen")
plt.xlabel("x")
plt.ylabel("Density")
plt.show()


estimated_mean = np.mean(dataB) # mean and standard deviation from the data
estimated_std = np.std(dataB)
print("Estimated mean:", estimated_mean)
print("Estimated standard deviation:", estimated_std)

true_likelihood = norm.pdf(dataB, loc=2, scale=3) # true likelihood
h_values = np.arange(0.01, 5.01, 0.1)
mse_hypercube = []
mse_gaussian = []
N = len(dataB)


for h in h_values:  # compute MSE for each h and kernel
    predicted_hypercube = np.zeros(N)
    predicted_gaussian = np.zeros(N)

    for i in range(N):
        x = dataB[i]
        u = (dataB - x) / h # compute all u values

        hypercube_values = np.where(np.abs(u) <= 0.5, 1, 0)# hypercube kernel
        predicted_hypercube[i] = np.sum(hypercube_values) / (N * h)

        
        gaussian_values = (1 / np.sqrt(2 * np.pi)) * np.exp(-0.5 * (u ** 2))# gaussian kernel
        predicted_gaussian[i] = np.sum(gaussian_values) / (N * h)

    mse_h = np.mean((predicted_hypercube - true_likelihood) ** 2)
    mse_g = np.mean((predicted_gaussian - true_likelihood) ** 2)

    mse_hypercube.append(mse_h)
    mse_gaussian.append(mse_g)

mse_hypercube = np.array(mse_hypercube)
mse_gaussian = np.array(mse_gaussian)

best_h_hypercube = h_values[np.argmin(mse_hypercube)]# find best h values
best_h_gaussian = h_values[np.argmin(mse_gaussian)]

print("Best h for hypercube kernel:", best_h_hypercube) #prints
print("Minimum MSE for hypercube kernel:", np.min(mse_hypercube))
print("Best h for Gaussian kernel:", best_h_gaussian)
print("Minimum MSE for Gaussian kernel:", np.min(mse_gaussian))

plt.figure(figsize=(9, 6))  # plot h vs MSE for both kernels
plt.plot(h_values, mse_hypercube, marker="o", label="Hypercube kernel")
plt.plot(h_values, mse_gaussian, marker="o", label="Gaussian kernel")
plt.title("Parzen Window MSE for Different h Values")
plt.xlabel("h")
plt.ylabel("Mean Squared Error")
plt.legend()
plt.grid(True)
plt.show()

train_data = pd.read_csv("dataC_KNNtrain.csv", header=None).values # load datasets
test_data = pd.read_csv("dataC_KNNtest.csv", header=None).values

X_train = train_data[:, :2]
y_train = train_data[:, 2].astype(int)
X_test = test_data[:, :2]
y_test = test_data[:, 2].astype(int)

def euclidean_distances(x, train_points): # computes the euclidean distance between a 2D point x and all 2D points in train_points
    distances = np.sqrt(
        (train_points[:, 0] - x[0]) ** 2 +
        (train_points[:, 1] - x[1]) ** 2
    )
    return distances


def k_nearest_neighbors(x, train_points, k): # i used the hit given (calls euclidean_distances fron q1), so this finds the indices of the nearest k neighbors of point x 
    distances = euclidean_distances(x, train_points)
    sorted_indices = np.argsort(distances)
    k_indices = sorted_indices[:k]
    return k_indices


def knn_classifier(train_data, test_data, k): # applies the kNN algorithm that returns probabilities with each row containing prob of class 0 and prob of class 1
    X_train = train_data[:, :2]
    y_train = train_data[:, 2].astype(int)
    X_test = test_data[:, :2]
    probabilities = np.zeros((len(X_test), 2))
    for i in range(len(X_test)):
        x = X_test[i]
        neighbor_indices = k_nearest_neighbors(x, X_train, k)
        neighbor_labels = y_train[neighbor_indices]
        class_0_count = np.sum(neighbor_labels == 0)
        class_1_count = np.sum(neighbor_labels == 1)
        probabilities[i, 0] = class_0_count / k
        probabilities[i, 1] = class_1_count / k

    return probabilities



k_values = [1, 2, 3, 5, 8, 10, 12, 14, 15] # test different k's
accuracies = []

for k in k_values:
    probabilities = knn_classifier(train_data, test_data, k)
    predicted_labels = np.argmax(probabilities, axis=1)
    accuracy = np.mean(predicted_labels == y_test)
    accuracies.append(accuracy)
    print("k =", k, "Accuracy =", accuracy)

accuracies = np.array(accuracies)


best_k = k_values[np.argmax(accuracies)]# best k
best_accuracy = np.max(accuracies)

print() #prints
print("Best k:", best_k)
print("Best accuracy:", best_accuracy)



plt.figure(figsize=(8, 5)) # plot k accuracy
plt.plot(k_values, accuracies, marker="o")
plt.title("k-NN Accuracy for Different k Values")
plt.xlabel("k")
plt.ylabel("Accuracy")
plt.grid(True)
plt.show()


x_min, x_max = X_train[:, 0].min() - 1, X_train[:, 0].max() + 1 # create a grid covering the feature space
y_min, y_max = X_train[:, 1].min() - 1, X_train[:, 1].max() + 1

xx, yy = np.meshgrid(
    np.linspace(x_min, x_max, 200),
    np.linspace(y_min, y_max, 200)
)

grid_points = np.column_stack((xx.ravel(), yy.ravel()))
grid_data = np.column_stack((grid_points, np.zeros(len(grid_points))))# create dummy grid data with a third label column because knn_classifier expects 3 columns

grid_probabilities = knn_classifier(train_data, grid_data, best_k)
grid_predictions = np.argmax(grid_probabilities, axis=1)
Z = grid_predictions.reshape(xx.shape)


plt.figure(figsize=(9, 7)) # plot decision boundary
plt.contourf(xx, yy, Z, alpha=0.3)

plt.scatter(
    X_train[y_train == 0, 0],
    X_train[y_train == 0, 1],
    label="Train class 0",
    edgecolor="black"
)

plt.scatter(
    X_train[y_train == 1, 0],
    X_train[y_train == 1, 1],
    label="Train class 1",
    edgecolor="black"
)

plt.title("kNN Decision Boundary with k = " + str(best_k))
plt.xlabel("Feature 1")
plt.ylabel("Feature 2")
plt.legend()
plt.grid(True)
plt.show()