$(document).ready(function() {
    fetchAvailablePetKeepers();
});

function fetchAvailablePetKeepers() {
    $.ajax({
        url: '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/AvailablePetKeepers',
        type: 'GET',
        dataType: 'json',
        success: function(petKeepers) {
            displayPetKeepers(petKeepers);
        },
        error: function(error) {
            console.error('Error fetching available pet keepers:', error);
        }
    });
}
function displayPetKeepers(petKeepers) {
    const listContainer = $('#petKeepersList');
    listContainer.empty();
    if (petKeepers.length === 0) {
        listContainer.append('<p>No available pet keepers found.</p>');
    } else {
        petKeepers.forEach(keeper => {
            const keeperInfo = `<div>
                                    <h3>${keeper.firstname} ${keeper.lastname}</h3>
                                    <p><strong>Email:</strong> ${keeper.email}</p>
                                    <p><strong>Location:</strong> ${keeper.city}, ${keeper.country}</p>
                                    <p><strong>Property:</strong> ${keeper.property}</p>
                                    <p><strong>Accommodates:</strong> ${keeper.catkeeper === 'true' ? 'Cats' : ''} ${keeper.dogkeeper === 'true' ? 'Dogs' : ''}</p>
                                </div>`;
            listContainer.append(keeperInfo);
        });
    }
}