import pandas as pd
import numpy as np
import matplotlib.pyplot as plt


df = pd.read_csv("dataset.csv") # Load the dataset


X = df[["feature_0", "feature_1"]].values # Extract the two features


original_labels = df["labels"].values # Original labels are 0 and 1


labels = np.array([1 if lab == 0 else -1 for lab in original_labels])
# convert labels to perceptron compatible values:
# class 0 -> +1
# class 1 -> -1

y = np.c_[X, np.ones(X.shape[0])]# Bias trick


n = y.shape[0] # number of samples

print("Dataset shape:", X.shape)
print("First 5 transformed labels:", labels[:5])

#1.1

plt.figure(figsize=(8, 6))# Scatter plot of the dataset


plt.scatter(
    X[original_labels == 0, 0],   # plot each class separately
    X[original_labels == 0, 1],
    label="Class 0",
    alpha=0.7
)

plt.scatter(
    X[original_labels == 1, 0],
    X[original_labels == 1, 1],
    label="Class 1",
    alpha=0.7
)

plt.xlabel("feature_0")
plt.ylabel("feature_1")
plt.title("Exercise 1 - Dataset Scatter Plot")
plt.legend()
plt.grid(True)
plt.show()

#1.2
def compute_accuracy(a, y, labels): # computes classification accuracy from scratch
    correct = 0
    total = len(labels)
    for i in range(total):
        score = np.matmul(a, y[i])
        if score >= 0:
            prediction = 1
        else:
            prediction = -1
        if prediction == labels[i]:
            correct += 1

    return correct / total


def train_single_sample(a, y, labels, n_iterations, lr, variable_lr=False, scheduler=None): # Fixed increment single sample Perceptron
    acc_history = []
    n_samples = len(labels)

    for iteration in range(1, n_iterations + 1):
        
        sample_index = (iteration - 1) % n_samples # single sample index.

        
        if variable_lr:
            current_lr = scheduler.get_next_lr() # select current learning rate
        else:
            current_lr = lr

        score = np.matmul(a, y[sample_index])# compute score

        if labels[sample_index] * score <= 0:    # perceptron update condition
            a = a + current_lr * labels[sample_index] * y[sample_index]

        
        accuracy = compute_accuracy(a, y, labels)# store accuracy at every iteration
        acc_history.append(accuracy)

        if iteration % n_samples == 0:
            print("Iteration:", iteration, "| Accuracy:", accuracy)# print accuracy every n samples iterations

    return a, acc_history



a_initial = np.array([0.0, 0.0, 0.0])# init model weights including bias

# hyperparams
n_iterations = 35001
lr = 1
variable_lr = False


a_fixed, acc_history_fixed = train_single_sample( # train the model
    a=a_initial.copy(),
    y=y,
    labels=labels,
    n_iterations=n_iterations,
    lr=lr,
    variable_lr=variable_lr
)

print("\nTrained model with fixed learning rate:")
print(a_fixed)

print("\nFinal training accuracy:")
print(compute_accuracy(a_fixed, y, labels))


#1.3
plt.figure(figsize=(8, 6))# plot accuracy history during training
plt.plot(acc_history_fixed)
plt.xlabel("Iteration")
plt.ylabel("Accuracy")
plt.title("Exercise 1 - Accuracy History with Fixed Learning Rate")
plt.grid(True)
plt.show()

#1.4 
def plot_model(a, X, original_labels): # plots the dataset and the decision boundary of a trained linear model
    plt.figure(figsize=(8, 6))
    
    plt.scatter(     # Scatter plot of the two classes
        X[original_labels == 0, 0],
        X[original_labels == 0, 1],
        label="Class 0",
        alpha=0.7
    )

    plt.scatter(
        X[original_labels == 1, 0],
        X[original_labels == 1, 1],
        label="Class 1",
        alpha=0.7
    )

    
    x_min = X[:, 0].min() - 1
    x_max = X[:, 0].max() + 1
    y_min = X[:, 1].min() - 1
    y_max = X[:, 1].max() + 1

    xx, yy = np.meshgrid(
        np.linspace(x_min, x_max, 300),
        np.linspace(y_min, y_max, 300)
    )

    zz = a[0] * xx + a[1] * yy + a[2]  # decision function based on the score

    plt.contour(xx, yy, zz, levels=[0], linewidths=2)# plot decision boundary where score is 0
    plt.xlabel("feature_0")
    plt.ylabel("feature_1")
    plt.title("Exercise 1 - Dataset with Learned Decision Boundary")
    plt.legend()
    plt.grid(True)
    plt.show()


plot_model(a_fixed, X, original_labels)# plot trained model with fixed learning rate


#1.5
class Scheduler:  # the variable learning rate scheduler
    def __init__(self, n):
        self.n = n
        self.i = 0
        self.k = 0
 
    def get_next_lr(self): #Returns the next learning rate
        self.i += 1

        
        self.k = self.k + (self.i % self.n) # Update k as we are told

        
        if self.k == 0:# Avoid division by zero but for i=1 and n>1 the k becomes 1
            return 1

        return 1 / (self.k ** 0.5)


scheduler = Scheduler(n=n)   # Init scheduler


a_initial = np.array([0.0, 0.0, 0.0])# reinit model weights


a_variable, acc_history_variable = train_single_sample(# retrain using vlr
    a=a_initial.copy(),
    y=y,
    labels=labels,
    n_iterations=n_iterations,
    lr=1,
    variable_lr=True,
    scheduler=scheduler
)

print("\nTrained model with variable learning rate:") #prints
print(a_variable)
print("\nFinal training accuracy:")
print(compute_accuracy(a_variable, y, labels))

plt.figure(figsize=(8, 6))# plot accuracy history for variable learning rate
plt.plot(acc_history_variable)

plt.xlabel("Iteration")
plt.ylabel("Accuracy")
plt.title("Exercise 1 - Accuracy History with Variable Learning Rate")
plt.grid(True)
plt.show()



plot_model(a_variable, X, original_labels)# Plot trained model with variable learning rate
plt.figure(figsize=(8, 6))# Compare the 2 accuracy histories
plt.plot(acc_history_fixed, label="Fixed learning rate")
plt.plot(acc_history_variable, label="Variable learning rate")
plt.xlabel("Iteration")
plt.ylabel("Accuracy")
plt.title("Exercise 1 - Fixed vs Variable Learning Rate")
plt.legend()
plt.grid(True)
plt.show()
print("Final accuracy with fixed learning rate:", compute_accuracy(a_fixed, y, labels))
print("Final accuracy with variable learning rate:", compute_accuracy(a_variable, y, labels))
print("\nFixed learning-rate model:")
print(a_fixed)
print("\nVariable learning-rate model:")
print(a_variable)



#2.1
def train_batch(a, y, labels, theta, batch_size, lr, variable_lr=False, scheduler=None): #Batch Perceptron algorithm
    acc_history = []
    error_history = []
    n_samples = len(labels)
    iteration = 0
    min_iterations = 50

    while True:
        iteration += 1
        
        if variable_lr:# select current learning rate
            current_lr = scheduler.get_next_lr()
        else:
            current_lr = lr

        total_update = np.array([0.0, 0.0, 0.0])
        for start in range(0, n_samples, batch_size):# go through the dataset in batches
            end = start + batch_size
            batch_y = y[start:end]
            batch_labels = labels[start:end]
            batch_update = np.array([0.0, 0.0, 0.0])
            
            for i in range(len(batch_labels)): # check every sample in the batch.
                score = np.matmul(a, batch_y[i])
                # if sample is misclassified go add its update
                if batch_labels[i] * score <= 0:
                    batch_update = batch_update + batch_labels[i] * batch_y[i]

            a = a + current_lr * batch_update # apply batch update
            total_update = total_update + current_lr * batch_update # keep track of total update magnitude

        
        error = np.sum(np.abs(total_update))# error is the sum of the absolute values of the updates.
        accuracy = compute_accuracy(a, y, labels)# compute accuracy
        acc_history.append(accuracy)
        error_history.append(error)
        print("Iteration:", iteration, "| Accuracy:", accuracy, "| Error:", error)
        
        if iteration >= min_iterations and error < theta:# stop only after at least 50 iterations.
            break

    return a, acc_history, error_history

#2.2
# Initialize model weights, including bias.
a_initial_batch = np.array([0.0, 0.0, 0.0])

# Hyperparameters.
theta = 0.01
batch_size = 32
lr = 1
variable_lr = False

# Train batch perceptron.
a_batch_fixed, acc_history_batch_fixed, error_history_batch_fixed = train_batch(
    a=a_initial_batch.copy(),
    y=y,
    labels=labels,
    theta=theta,
    batch_size=batch_size,
    lr=lr,
    variable_lr=variable_lr
)

print("\nTrained batch model with fixed learning rate:")
print(a_batch_fixed)

print("\nFinal training accuracy:")
print(compute_accuracy(a_batch_fixed, y, labels))


#2.3
# Plot accuracy history during batch training.
plt.figure(figsize=(8, 6))
plt.plot(acc_history_batch_fixed)

plt.xlabel("Iteration")
plt.ylabel("Accuracy")
plt.title("Exercise 2 - Batch Perceptron Accuracy History")
plt.grid(True)
plt.show()

# Plot error history during batch training.
plt.figure(figsize=(8, 6))
plt.plot(error_history_batch_fixed)

plt.xlabel("Iteration")
plt.ylabel("Error")
plt.title("Exercise 2 - Batch Perceptron Error History")
plt.grid(True)
plt.show()

#2.4
plot_model(a_batch_fixed, X, original_labels)


#2.5
# Initialize scheduler for variable learning rate.
scheduler_batch = Scheduler(n=n)

# Reinitialize model weights.
a_initial_batch = np.array([0.0, 0.0, 0.0])

# Retrain batch perceptron with variable learning rate.
a_batch_variable, acc_history_batch_variable, error_history_batch_variable = train_batch(
    a=a_initial_batch.copy(),
    y=y,
    labels=labels,
    theta=theta,
    batch_size=batch_size,
    lr=1,
    variable_lr=True,
    scheduler=scheduler_batch
)

print("\nTrained batch model with variable learning rate:")
print(a_batch_variable)

print("\nFinal training accuracy:")
print(compute_accuracy(a_batch_variable, y, labels))
# Plot dataset with variable learning-rate batch perceptron decision boundary.
plot_model(a_batch_variable, X, original_labels)

# Compare accuracy histories.
plt.figure(figsize=(8, 6))

plt.plot(acc_history_batch_fixed, label="Fixed learning rate")
plt.plot(acc_history_batch_variable, label="Variable learning rate")

plt.xlabel("Iteration")
plt.ylabel("Accuracy")
plt.title("Exercise 2 - Batch Accuracy Comparison")
plt.legend()
plt.grid(True)
plt.show()


# Compare error histories.
plt.figure(figsize=(8, 6))

plt.plot(error_history_batch_fixed, label="Fixed learning rate")
plt.plot(error_history_batch_variable, label="Variable learning rate")

plt.xlabel("Iteration")
plt.ylabel("Error")
plt.title("Exercise 2 - Batch Error Comparison")
plt.legend()
plt.grid(True)
plt.show()


print("Final accuracy with fixed learning rate:", compute_accuracy(a_batch_fixed, y, labels))
print("Final accuracy with variable learning rate:", compute_accuracy(a_batch_variable, y, labels))

print("\nFixed learning-rate batch model:")
print(a_batch_fixed)

print("\nVariable learning-rate batch model:")
print(a_batch_variable)